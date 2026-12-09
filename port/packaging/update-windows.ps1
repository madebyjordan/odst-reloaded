# Auto-updater called by Halo3ODST.exe before launch.
# Exit 0 to continue launching, or 10 to relaunch after a successful update.
# With -Report (the launcher's "Check for update") a failure is told apart: 11 when the release list
# could not be read, 12 when a newer release exists but could not be installed, 13 when this copy is not
# a numbered release (a test build), which is never updated, 14 when the person cancelled the download.
# -Report also prints what is happening, one line at a time, for the launcher to show:
#   LATEST <version>           a newer release was found and is about to be downloaded
#   PROGRESS <0..100> <text>   how far along it is
#   INSTALLING                 files are being replaced; from here on a cancel is ignored
# -CancelEvent names a Windows event the launcher sets when the person cancels.
# -CheckOnly (with -Report) only looks: when a newer release that this copy could install exists it prints
# LATEST and "NOTES <the release notes as plain text, UTF-8, in base64>", and exits with 20.
#
# Beta builds, for invited players only. A player with an access code can follow a line of beta builds
# ("channel") instead of the releases. The builds are tagged vX.Y.Z-<channel>.<n> and are handed out by the
# Halo 3 Online server (server/server.js, /beta/v1), which checks the code and the player's own sign-in.
#   -Channel <id>   the channel this copy follows; empty for the releases, which is all that anyone without
#                   a code ever sees. With a channel, -Report can also print
#                     BETA_ENDED <why>   the code no longer opens this channel: this copy follows the releases again
#                     BETA_EMPTY         the channel has no build yet
#                     BETA_MOVED <id> <name>  another channel has taken over from this one: this copy follows it now
#                   and exit with 35 when the beta service does not know this PC's gamertag.
#   -Redeem         only asks the server what a code opens: prints "CHANNEL <id> <name>" for each channel and
#                   exits with 30, or 31 the server could not be reached, 32 wrong code, 33 the code is switched
#                   off, 34 it belongs to another player, 35 this gamertag has not played online from this PC,
#                   36 the server has no beta builds, 37 too many wrong codes, 38 that beta has finished.
#   -DataDir, -Gamertag   where the game keeps the player's sign-in, and which player it is
# The code itself comes in the environment (ODST_BETA_CODE), never on the command line.
param(
    [Parameter(Mandatory = $true)]
    [string]$InstallDir,

    [string]$CurrentVersion = "unknown",
    [string]$Repo = "madebyjordan/odst-reloaded",
    [switch]$Force,
    [switch]$Report,
    [switch]$CheckOnly,
    [string]$CancelEvent,
    [string]$Channel = "",
    [string]$DataDir = "",
    [string]$Gamertag = "",
    [switch]$Redeem
)

if ($env:RECOMPLAUNCHER -eq '1') { exit 0 }

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
$CheckFailed = if ($Report) { 11 } else { 0 }
$InstallFailed = if ($Report) { 12 } else { 0 }

function Send-Report([string]$Line) {
    if ($Report) {
        [Console]::Out.WriteLine($Line)
        [Console]::Out.Flush()
    }
}

$Cancel = $null
if ($CancelEvent) {
    try { $Cancel = [Threading.EventWaitHandle]::OpenExisting($CancelEvent) } catch { }
}
function Stop-IfCancelled {
    if ($null -ne $Cancel -and $Cancel.WaitOne(0)) { throw [OperationCanceledException]::new() }
}

# A version this updater can put in order: a release "v1.2.3" (or a build made a few commits after one,
# "v1.2.3-4-gabc1234"), or a beta build "v1.2.3-<line>.<n>". Line is the line of beta builds, "" for a release.
function Get-BuildVersion([string]$Text) {
    $Number = $null
    $Match = [regex]::Match($Text, '^v?([0-9]+\.[0-9]+\.[0-9]+)(?:-([0-9]+)-g[0-9a-fA-F]+)?(?:-dirty)?\z')
    if ($Match.Success) {
        $Distance = if ($Match.Groups[2].Success) { $Match.Groups[2].Value } else { '0' }
        if ([version]::TryParse("$($Match.Groups[1].Value).$Distance", [ref]$Number)) {
            return [pscustomobject]@{ Number = $Number; Line = ''; Build = 0 }
        }
        return
    }
    $Match = [regex]::Match($Text, '^v?([0-9]+\.[0-9]+\.[0-9]+)-([a-z][a-z0-9]{0,15})\.([0-9]{1,5})\z')
    if ($Match.Success -and [version]::TryParse("$($Match.Groups[1].Value).0", [ref]$Number)) {
        return [pscustomobject]@{ Number = $Number; Line = $Match.Groups[2].Value; Build = [int]$Match.Groups[3].Value }
    }
}

# Whether the build $Want should take the place of the build $Have. Within one line of builds only a newer
# one does. Across lines it always does: $Want is then the newest build of what this copy follows, which is
# how a player moves on to a beta and, whatever the numbers say, back to the release.
function Test-Replaces($Have, $Want) {
    if ($Have.Line -ne $Want.Line) { return $true }
    if ($Want.Number -ne $Have.Number) { return $Want.Number -gt $Have.Number }
    return $Want.Build -gt $Have.Build
}

# Whether build $A is further on than build $B. A release is further on than the betas that led up to it.
function Test-Ahead($A, $B) {
    if ($A.Number -ne $B.Number) { return $A.Number -gt $B.Number }
    if ($A.Line -eq $B.Line) { return $A.Build -gt $B.Build }
    return $A.Line -eq ''
}

$LocalVersion = Get-BuildVersion $CurrentVersion
if ($null -eq $LocalVersion -and -not $Redeem) { exit $(if ($Report) { 13 } else { 0 }) }
if ($Channel -cnotmatch '^[a-z][a-z0-9]{0,15}\z') { $Channel = "" }
if ($env:ODST_UPDATE_REPO) { $Repo = $env:ODST_UPDATE_REPO }
$ApiUrl = if ($env:ODST_UPDATE_API_URL) {
    $env:ODST_UPDATE_API_URL
} else {
    "https://api.github.com/repos/$Repo/releases/latest"
}

$ApiUri = $null
if (-not [uri]::TryCreate($ApiUrl, [UriKind]::Absolute, [ref]$ApiUri) -or
    ($ApiUri.Scheme -ne 'https' -and $ApiUri.Scheme -ne 'http')) {
    exit $CheckFailed
}

$Token = $null
if ($ApiUri.Scheme -eq 'https' -and $ApiUri.Host -eq 'api.github.com' -and $ApiUri.IsDefaultPort) {
    $Token = if ($env:ODST_UPDATE_TOKEN) { $env:ODST_UPDATE_TOKEN } elseif ($env:ODST_GITHUB_TOKEN) { $env:ODST_GITHUB_TOKEN } else { $env:GITHUB_TOKEN }
}

# GitHub's API answers one address only 60 times an hour, and an address can be shared (a household, a campus,
# a VPN). Its website keeps no such count, so when the API does not answer the release is read from there.
# ODST_UPDATE_WEB_URL names another site with the same addresses. A release list given by
# ODST_UPDATE_API_URL is the only source unless that is set too.
$WebUri = $null
$WebUrl = if ($env:ODST_UPDATE_WEB_URL) {
    $env:ODST_UPDATE_WEB_URL.TrimEnd('/')
} elseif (-not $env:ODST_UPDATE_API_URL) {
    "https://github.com/$Repo"
}
if ($WebUrl -and (-not [uri]::TryCreate($WebUrl, [UriKind]::Absolute, [ref]$WebUri) -or
        ($WebUri.Scheme -ne 'https' -and $WebUri.Scheme -ne 'http'))) {
    $WebUri = $null
}

# One page: whether it was found, where it forwards to (unless -Follow goes there), and its text. Nothing
# when it could not be read.
# Use an explicit wall-clock wait because Windows PowerShell's web cmdlet
# timeout can be exceeded by DNS resolution.
function Get-Page([uri]$Uri, [string]$Accept, [string]$Bearer, [switch]$Follow, [hashtable]$Headers, [string]$Post,
    [int]$Wait = 3000) {
    $Handler = $null
    $Client = $null
    $Response = $null
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        Add-Type -AssemblyName System.Net.Http
        $Handler = [Net.Http.HttpClientHandler]::new()
        $Handler.AllowAutoRedirect = [bool]$Follow
        $Client = [Net.Http.HttpClient]::new($Handler)
        $Client.MaxResponseContentBufferSize = 1048576
        $Client.DefaultRequestHeaders.UserAgent.ParseAdd('odst-reloaded-updater')
        $Client.DefaultRequestHeaders.Accept.ParseAdd($Accept)
        if ($Bearer) {
            $Client.DefaultRequestHeaders.Authorization = [Net.Http.Headers.AuthenticationHeaderValue]::new('Bearer', $Bearer)
        }

        if ($Headers) {
            foreach ($Name in $Headers.Keys) {
                [void]$Client.DefaultRequestHeaders.TryAddWithoutValidation($Name, [string]$Headers[$Name])
            }
        }

        $Request = if ($Post) {
            $Client.PostAsync($Uri, [Net.Http.StringContent]::new($Post, [Text.Encoding]::UTF8, 'application/json'))
        } else {
            $Client.GetAsync($Uri)
        }
        if (-not $Request.Wait($Wait)) { return $null }
        $Response = $Request.Result
        $Location = if ($Response.Headers.Location) { $Response.Headers.Location.OriginalString } else { "" }
        return [pscustomobject]@{
            Ok       = $Response.IsSuccessStatusCode
            Status   = [int]$Response.StatusCode
            Location = $Location
            Text     = $Response.Content.ReadAsStringAsync().GetAwaiter().GetResult()
        }
    } catch {
        return $null
    } finally {
        if ($Response) { $Response.Dispose() }
        if ($Client) { $Client.Dispose() }
        if ($Handler) { $Handler.Dispose() }
    }
}

# The latest release as the website gives it. "releases/latest" forwards to the release's own page, whose
# address ends in its tag, and a release's files sit at addresses made of the tag and the file's name.
function Get-WebRelease {
    $Page = Get-Page ([uri]"$WebUrl/releases/latest") 'text/html'
    if (-not $Page) { return $null }
    $Match = [regex]::Match($Page.Location, '/releases/tag/(v?[0-9]+\.[0-9]+\.[0-9]+)\z')
    if (-not $Match.Success) { return $null }
    $Tag = $Match.Groups[1].Value
    $Assets = foreach ($Name in @("Halo3ODST-Setup.exe", "Halo3ODST-Setup.exe.sha256",
            "Halo3ODST-Windows-Portable.zip", "Halo3ODST-Windows-Portable.zip.sha256")) {
        [pscustomobject]@{ name = $Name; browser_download_url = "$WebUrl/releases/download/$Tag/$Name"; size = 0 }
    }
    return [pscustomobject]@{ tag_name = $Tag; assets = @($Assets); body = ""; from_web = $true }
}

# The website's notes for a release, from its feed of releases. They are HTML there: its marks are turned
# into the line breaks and bullets the API's Markdown would have given. Empty when they could not be read.
function Get-WebNotes([string]$Tag) {
    $Page = Get-Page ([uri]"$WebUrl/releases.atom") 'application/atom+xml'
    if (-not $Page -or -not $Page.Ok) { return "" }
    foreach ($Entry in [regex]::Matches($Page.Text, '(?s)<entry>.*?</entry>')) {
        if (-not $Entry.Value.Contains("/releases/tag/$Tag`"")) { continue }
        $Content = [regex]::Match($Entry.Value, '(?s)<content[^>]*>(.*?)</content>')
        if (-not $Content.Success) { return "" }
        $Text = [Net.WebUtility]::HtmlDecode($Content.Groups[1].Value)
        $Text = $Text -replace '\s+', ' '
        $Text = $Text -replace '(?i)<br ?/?>', "`n"
        $Text = $Text -replace '(?i)<li[^>]*>', ("`n" + [char]0x2022 + ' ')
        $Text = $Text -replace '(?i)<(p|h[1-6]|pre|blockquote|tr)[^>]*>', "`n`n"
        $Text = $Text -replace '(?i)</(p|ul|ol|pre|blockquote|table)>', "`n`n"
        $Text = $Text -replace '<[^>]+>', ''
        $Text = [Net.WebUtility]::HtmlDecode($Text)
        return ($Text -replace '(?m)^[ \t]+', '')
    }
    return ""
}

# The beta service is part of the Halo 3 Online server: the same address the game signs in to by default
# (PORT_CONFIG_DEFAULT_LIVE_SERVER in port/sdk/runtime/port_config.c). ODST_BETA_SERVER names another, for tests.
$BetaServer = if ($env:ODST_BETA_SERVER) { $env:ODST_BETA_SERVER.TrimEnd('/') } else { 'https://34-68-131-83.sslip.io' }
$BetaCode = [string]$env:ODST_BETA_CODE
$BetaAccount = $null

function Get-Origin([string]$Url) {
    $Uri = $null
    if (-not [uri]::TryCreate($Url, [UriKind]::Absolute, [ref]$Uri)) { return "" }
    $Port = if ($Uri.IsDefaultPort) { "" } else { ":$($Uri.Port)" }
    return "$($Uri.Scheme)://$($Uri.Host)$Port".ToLowerInvariant()
}

# The sign-in the game saved for this gamertag on the beta service's server (live_account.<name>.<id>.json in
# the data folder, written by port/sdk/online/live.c). It proves to the server which player is asking, so an
# access code only ever works for the player it was given to. Nothing when this gamertag never played online here.
function Get-BetaAccount {
    if (-not $DataDir -or -not $Gamertag) { return $null }
    $Slug = -join ($Gamertag.ToLowerInvariant().ToCharArray() | ForEach-Object { if ("$_" -cmatch '[a-z0-9]') { $_ } else { '-' } })
    $Server = Get-Origin $BetaServer
    $Files = Get-ChildItem -LiteralPath $DataDir -Filter "live_account.$Slug.*.json" -File -ErrorAction SilentlyContinue
    foreach ($File in $Files) {
        try {
            $Saved = Get-Content -LiteralPath $File.FullName -Raw | ConvertFrom-Json
            if ($Saved.token -and (Get-Origin ([string]$Saved.server)) -eq $Server) { return [string]$Saved.token }
        } catch { }
    }
}

# One request to the beta service. Nothing when it could not be reached.
function Invoke-Beta([string]$Path, [string]$Post) {
    $Uri = $null
    if (-not [uri]::TryCreate($BetaServer + $Path, [UriKind]::Absolute, [ref]$Uri) -or
        ($Uri.Scheme -ne 'https' -and $Uri.Scheme -ne 'http')) {
        return $null
    }
    $Headers = @{ 'X-Halo3-Beta-Code' = $BetaCode; 'X-Halo3-Launcher' = ($CurrentVersion -replace '[^0-9A-Za-z_.+-]', '') }
    return Get-Page $Uri 'application/json' $BetaAccount -Headers $Headers -Post $Post -Wait 12000
}

# What the beta service said, as one of -Redeem's exit codes; 0 when it agreed.
function Get-BetaAnswer($Page) {
    if (-not $Page) { return 31 }
    if ($Page.Ok) { return 0 }
    $Why = ""
    try { $Why = [string]($Page.Text | ConvertFrom-Json).error } catch { }
    if ($Page.Status -eq 401) { return 35 }
    if ($Page.Status -eq 404) { return 36 }
    if ($Page.Status -eq 429) { return 37 }
    if ($Page.Status -eq 403) {
        if ($Why -eq 'code_revoked') { return 33 }
        if ($Why -eq 'code_taken') { return 34 }
        if ($Why -eq 'beta_closed') { return 38 }
        if ($Why -eq 'code_unknown') { return 32 }
    }
    return 31
}

if ($Redeem) {
    if (-not $BetaCode) { exit 32 }
    $BetaAccount = Get-BetaAccount
    if (-not $BetaAccount) { exit 35 }
    $Page = Invoke-Beta '/beta/v1/redeem' (@{ code = $BetaCode } | ConvertTo-Json -Compress)
    $Answer = Get-BetaAnswer $Page
    if ($Answer) { exit $Answer }
    $Found = 0
    try {
        foreach ($Opened in ($Page.Text | ConvertFrom-Json).channels) {
            if ("$($Opened.id)" -cmatch '^[a-z][a-z0-9]{0,15}\z' -and $Opened.name) {
                [Console]::Out.WriteLine("CHANNEL $($Opened.id) $(([string]$Opened.name) -replace '[^\x20-\x7E]', '')")
                $Found++
            }
        }
    } catch { }
    [Console]::Out.Flush()
    exit $(if ($Found) { 30 } else { 31 })
}

$Release = $null
$Page = Get-Page $ApiUri 'application/vnd.github+json' $Token -Follow
if ($Page -and $Page.Ok) {
    try { $Release = $Page.Text | ConvertFrom-Json } catch { }
}
if ((-not $Release -or -not $Release.tag_name) -and $WebUri) {
    $Release = Get-WebRelease
    # Nothing on the website needs the token, and it is never sent there.
    if ($Release) { $Token = $null }
}
# Plain http is for a test server only: never for a release found over https.
$AllowHttp = if (-not $Release) { $false } elseif ($Release.from_web) { $WebUri.Scheme -eq 'http' } else { $ApiUri.Scheme -eq 'http' }
$LatestVersion = if ($Release) { Get-BuildVersion $Release.tag_name } else { $null }

# A copy that follows a line of beta builds: the newest of that line, unless the release has gone past it (the
# beta became a release), in which case the release. When the code no longer opens the line, the release again.
if ($Channel) {
    $BetaAccount = Get-BetaAccount
    if (-not $BetaAccount -or -not $BetaCode) { exit $(if ($Report) { 35 } else { 0 }) }
    $Page = Invoke-Beta "/beta/v1/release?channel=$Channel"
    $Answer = Get-BetaAnswer $Page
    if ($Answer -eq 35) { exit $(if ($Report) { 35 } else { 0 }) }
    if ($Answer -in 32, 33, 34, 38) {
        Send-Report "BETA_ENDED $(@{ 32 = 'unknown'; 33 = 'off'; 34 = 'taken'; 38 = 'finished' }[$Answer])"
        $Channel = ""
    } elseif ($Answer) {
        exit $CheckFailed
    } else {
        $Answered = $null
        try { $Answered = $Page.Text | ConvertFrom-Json } catch { exit $CheckFailed }
        $Beta = $Answered.release
        # Another line has taken over from the one this copy followed: it follows that one from now on.
        $Moved = $Answered.channel
        if ($Moved -and ([string]$Moved.id) -cmatch '^[a-z][a-z0-9]{0,15}\z' -and [string]$Moved.id -cne $Channel) {
            $MovedName = ([string]$Moved.name) -replace '[^\x20-\x7E]', ''
            Send-Report "BETA_MOVED $($Moved.id) $MovedName"
            $Channel = [string]$Moved.id
        }
        $BetaVersion = if ($Beta -and $Beta.tag_name) { Get-BuildVersion $Beta.tag_name } else { $null }
        if ($null -eq $BetaVersion -or $BetaVersion.Line -ne $Channel) {
            Send-Report "BETA_EMPTY"
        } elseif ($null -eq $LatestVersion -or (Test-Ahead $BetaVersion $LatestVersion)) {
            $Release = $Beta
            $LatestVersion = $BetaVersion
            $Token = $null
            $AllowHttp = $BetaServer.StartsWith('http://')
        }
    }
}
if (-not $Release) { exit $CheckFailed }

# Only a release, or a build of the line this copy follows, is ever installed.
if ($null -eq $LatestVersion -or ($LatestVersion.Line -ne '' -and $LatestVersion.Line -ne $Channel) -or
    -not (Test-Replaces $LocalVersion $LatestVersion)) {
    if ($Force -and $null -ne $LatestVersion -and $LatestVersion.Line -eq $LocalVersion.Line -and
        $LatestVersion.Number -eq $LocalVersion.Number -and $LatestVersion.Build -eq $LocalVersion.Build) {
        Write-Host "odst: already up to date ($CurrentVersion)"
    }
    exit 0
}

Send-Report "LATEST $($Release.tag_name)"

function Get-ReleaseAsset([string]$Name) {
    $Release.assets | Where-Object { $_.name -ceq $Name } | Select-Object -First 1
}

# Keep installer and portable installs in their original format.
$Package = $null
if (Test-Path -LiteralPath (Join-Path $InstallDir "Uninstall.exe") -PathType Leaf) {
    $Package = Get-ReleaseAsset "Halo3ODST-Setup.exe"
}
if (-not $Package) { $Package = Get-ReleaseAsset "Halo3ODST-Windows-Portable.zip" }
if (-not $Package) { $Package = Get-ReleaseAsset "Halo3ODST-Windows.zip" }
if (-not $Package) { exit $InstallFailed }
$Checksum = Get-ReleaseAsset "$($Package.name).sha256"
if (-not $Checksum) { exit $InstallFailed }
$IsInstaller = $Package.name -ceq "Halo3ODST-Setup.exe"

# Release notes are written in Markdown. The launcher shows plain text, so the marks are taken out.
function Format-Notes([string]$Text) {
    if (-not $Text) { return "" }
    $Text = $Text -replace "`r", ""
    $Text = $Text -replace '(?s)<!--.*?-->', ''
    $Text = $Text -replace '<[^>\n]+>', ''
    $Text = $Text -replace '!\[[^\]]*\]\([^)]*\)', ''
    $Text = $Text -replace '\[([^\]]+)\]\([^)]*\)', '$1'
    $Text = $Text -replace '(?m)^[ \t]*#{1,6}[ \t]*', ''
    $Text = $Text -replace '(?m)^[ \t]*([-*_][ \t]*){3,}$', ''
    $Text = $Text -replace '(?m)^([ \t]*)[-*+][ \t]+', ('$1' + [char]0x2022 + ' ')
    $Text = $Text -replace '(\*\*|__|`)', ''
    $Text = $Text -replace '[\uD800-\uDFFF\u2600-\u27BF\uFE0F\u200D]', ''
    $Text = $Text -replace '(?m)[ \t]+$', ''
    $Text = ($Text -replace '\n{3,}', "`n`n").Trim()
    # The launcher puts its own "What's new" heading above the notes.
    $Text = ($Text -replace "\A(What['’]?s (new|changed)|Release notes|Changelog)[ \t]*:?[ \t]*(\n|\z)", '').Trim()
    if ($Text.Length -gt 6000) { $Text = $Text.Substring(0, 6000).TrimEnd() + "`n..." }
    return $Text
}

if ($CheckOnly) {
    $Body = if ($Release.from_web) { Get-WebNotes $Release.tag_name } else { [string]$Release.body }
    $Notes = Format-Notes $Body
    if ($Notes) { Send-Report ("NOTES " + [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($Notes))) }
    exit 20
}

function Save-ReleaseAsset($Asset, [string]$Destination, [int]$Timeout, [switch]$Progress) {
    $Headers = @{ "User-Agent" = "odst-reloaded-updater"; "Accept" = "application/octet-stream" }
    $Url = $Asset.browser_download_url
    if ($Asset.path) {
        # A file of a beta build: the beta service checks the code again and answers with a link to the
        # file that works for a short while. The file itself comes from where that link points.
        $Page = Invoke-Beta ([string]$Asset.path)
        $Url = $null
        if ($Page -and $Page.Ok) { try { $Url = [string]($Page.Text | ConvertFrom-Json).url } catch { } }
        if (-not $Url) { throw "The beta service gave no download link" }
    } elseif ($Token) {
        $Url = $Asset.url
        $Headers["Authorization"] = "Bearer $Token"
    }
    $Uri = $null
    if (-not [uri]::TryCreate($Url, [UriKind]::Absolute, [ref]$Uri) -or
        ($Uri.Scheme -ne 'https' -and ($Uri.Scheme -ne 'http' -or -not $AllowHttp)) -or
        ($Token -and ($Uri.Host -ne 'api.github.com' -or -not $Uri.IsDefaultPort))) {
        throw "Invalid release asset URL"
    }
    if (-not ($Progress -and $Report)) {
        Invoke-WebRequest -UseBasicParsing -Uri $Uri -Headers $Headers -OutFile $Destination -TimeoutSec $Timeout
        return
    }

    # The same request, read a piece at a time so the launcher can show how far it is and stop it.
    $Request = [Net.HttpWebRequest][Net.WebRequest]::Create($Uri)
    $Request.UserAgent = $Headers["User-Agent"]
    $Request.Accept = $Headers["Accept"]
    if ($Headers.ContainsKey("Authorization")) { $Request.Headers["Authorization"] = $Headers["Authorization"] }
    $Request.Timeout = $Timeout * 1000
    $Request.ReadWriteTimeout = 60000
    $Reply = $null
    $In = $null
    $Out = $null
    try {
        $Reply = $Request.GetResponse()
        $Total = [long]$Reply.ContentLength
        if ($Total -le 0) { $Total = [long]$Asset.size }
        $In = $Reply.GetResponseStream()
        $Out = [IO.File]::Create($Destination)
        $Buffer = New-Object byte[] 262144
        $Done = [long]0
        $Clock = [Diagnostics.Stopwatch]::StartNew()
        Send-Report "PROGRESS 0 Downloading"
        while (($Read = $In.Read($Buffer, 0, $Buffer.Length)) -gt 0) {
            $Out.Write($Buffer, 0, $Read)
            $Done += $Read
            if ($Clock.ElapsedMilliseconds -ge 200) {
                $Clock.Restart()
                Stop-IfCancelled
                $Percent = if ($Total -gt 0) { [int][Math]::Min(88, [Math]::Floor(88 * $Done / $Total)) } else { 0 }
                $Amount = if ($Total -gt 0) {
                    "{0} of {1} MB" -f [Math]::Floor($Done / 1MB), [Math]::Ceiling($Total / 1MB)
                } else {
                    "{0} MB" -f [Math]::Floor($Done / 1MB)
                }
                Send-Report "PROGRESS $Percent Downloading ($Amount)"
            }
        }
    } finally {
        if ($Out) { $Out.Dispose() }
        if ($In) { $In.Dispose() }
        if ($Reply) { $Reply.Dispose() }
    }
}

$Lock = $null
$TempDir = $null
$Backups = [ordered]@{}
$Targets = [Collections.Generic.List[string]]::new()
$RestoreFailed = $false
$Cancelled = $false
$VersionPath = Join-Path $InstallDir "VERSION"

try {
    # The install directory also keeps staged moves on the same volume.
    $LockPath = Join-Path $InstallDir ".halo3-odst-update.lock"
    try {
        $Lock = [IO.FileStream]::new($LockPath, [IO.FileMode]::OpenOrCreate, [IO.FileAccess]::ReadWrite,
            [IO.FileShare]::None, 1, [IO.FileOptions]::DeleteOnClose)
    } catch {
        exit $InstallFailed
    }

    $InstalledVersion = Get-BuildVersion (Get-Content -LiteralPath $VersionPath -Raw).Trim()
    if ($null -eq $InstalledVersion -or -not (Test-Replaces $InstalledVersion $LatestVersion)) { exit 0 }

    $TempDir = Join-Path $InstallDir (".halo3-odst-update-" + [guid]::NewGuid().ToString("N"))
    [IO.Directory]::CreateDirectory($TempDir) | Out-Null
    $ShaPath = Join-Path $TempDir $Checksum.name
    Save-ReleaseAsset $Checksum $ShaPath 5
    if ((Get-Item -LiteralPath $ShaPath).Length -gt 4096) { exit $InstallFailed }
    $Digest = [regex]::Match((Get-Content -LiteralPath $ShaPath -Raw).Trim(), '\A([0-9a-fA-F]{64})(?:[ \t]+[^\r\n]*)?\z')
    if (-not $Digest.Success) { exit $InstallFailed }

    $PackagePath = Join-Path $TempDir $Package.name
    Save-ReleaseAsset $Package $PackagePath 120 -Progress
    Stop-IfCancelled
    Send-Report "PROGRESS 90 Checking the download"
    $Actual = (Get-FileHash -LiteralPath $PackagePath -Algorithm SHA256).Hash
    if ($Actual -ne $Digest.Groups[1].Value) { exit $InstallFailed }

    $Stage = Join-Path $TempDir "stage"
    $BackupDir = Join-Path $TempDir "backup"
    [IO.Directory]::CreateDirectory($Stage) | Out-Null
    [IO.Directory]::CreateDirectory($BackupDir) | Out-Null
    if ($IsInstaller) {
        $Names = @("Halo3ODST.exe", "bin", "SHADER_ABI", "BUILD_MANIFEST.txt", "recomplauncher.json", "Uninstall.exe", "VERSION")
        $BinDir = Join-Path $InstallDir "bin"
        if (Test-Path -LiteralPath $BinDir -PathType Container) {
            Copy-Item -LiteralPath $BinDir -Destination $Stage -Recurse -Force
        }
    } else {
        $ExtractDir = Join-Path $TempDir "extracted"
        Send-Report "PROGRESS 92 Unpacking"
        Expand-Archive -LiteralPath $PackagePath -DestinationPath $ExtractDir
        $SourceRoot = $ExtractDir
        foreach ($Folder in @("Halo3ODST-Windows-Portable", "Halo3ODST-Windows")) {
            $WrappedRoot = Join-Path $ExtractDir $Folder
            if (Test-Path -LiteralPath $WrappedRoot -PathType Container) {
                $SourceRoot = $WrappedRoot
                break
            }
        }
        if (-not (Test-Path -LiteralPath (Join-Path $SourceRoot "Halo3ODST.exe") -PathType Leaf) -or
            -not (Test-Path -LiteralPath (Join-Path $SourceRoot "bin/halo3-odst.exe") -PathType Leaf)) {
            exit $InstallFailed
        }
        # The package must be the build that was announced, or a later one of the same line.
        $PackageVersion = Get-BuildVersion (Get-Content -LiteralPath (Join-Path $SourceRoot "VERSION") -Raw).Trim()
        if ($null -eq $PackageVersion -or $PackageVersion.Line -ne $LatestVersion.Line -or
            (Test-Replaces $PackageVersion $LatestVersion)) {
            exit $InstallFailed
        }

        # The zip carries portable.txt, which makes a folder portable (.\userdata, .\userdata\profiles). A folder
        # without it uses the installed defaults (%LOCALAPPDATA%\halo3-odst and halo-profiles): it keeps them, or the
        # update would start it over with a new Player 1 and default settings.
        $KeepInstalledDefaults = -not (Test-Path -LiteralPath (Join-Path $InstallDir "portable.txt") -PathType Leaf)
        $Entries = Get-ChildItem -LiteralPath $SourceRoot |
            Where-Object { -not ($KeepInstalledDefaults -and $_.Name -eq "portable.txt") } |
            Sort-Object { $_.Name -eq "VERSION" }
        $Names = @($Entries.Name)
        foreach ($Entry in $Entries) {
            $Existing = Join-Path $InstallDir $Entry.Name
            if ($Entry.PSIsContainer -and (Test-Path -LiteralPath $Existing -PathType Container)) {
                Copy-Item -LiteralPath $Existing -Destination $Stage -Recurse -Force
            }
            Copy-Item -LiteralPath $Entry.FullName -Destination $Stage -Recurse -Force
        }
    }

    # The last moment the update can be cancelled: after this, files are replaced.
    Stop-IfCancelled
    Send-Report "INSTALLING"
    Send-Report "PROGRESS 96 Installing"

    # Rename the running launcher and back up the other package paths before
    # publishing anything. Keep the old launcher until Windows releases it.
    $OldLauncher = Join-Path $InstallDir "Halo3ODST.exe.old"
    if (Test-Path -LiteralPath $OldLauncher -PathType Leaf) { Remove-Item -LiteralPath $OldLauncher -Force }
    foreach ($Name in $Names) {
        $Path = Join-Path $InstallDir $Name
        if (Test-Path -LiteralPath $Path) {
            $Backup = if ($Name -eq "Halo3ODST.exe") { $OldLauncher } else { Join-Path $BackupDir $Name }
            Move-Item -LiteralPath $Path -Destination $Backup
            $Backups[$Path] = $Backup
        }
        $Targets.Add($Path)
    }

    foreach ($Entry in (Get-ChildItem -LiteralPath $Stage | Sort-Object { $_.Name -eq "VERSION" })) {
        Move-Item -LiteralPath $Entry.FullName -Destination $InstallDir
    }
    if ($IsInstaller) {
        # NSIS requires /D to be the last argument and its path to be unquoted.
        $Setup = Start-Process -FilePath $PackagePath -ArgumentList "/S /D=$InstallDir" -Wait -PassThru
        $InstalledVersion = Get-BuildVersion (Get-Content -LiteralPath $VersionPath -Raw).Trim()
        if ($Setup.ExitCode -ne 0 -or $null -eq $InstalledVersion -or $InstalledVersion.Line -ne $LatestVersion.Line -or
            (Test-Replaces $InstalledVersion $LatestVersion) -or
            -not (Test-Path -LiteralPath (Join-Path $InstallDir "Halo3ODST.exe") -PathType Leaf) -or
            -not (Test-Path -LiteralPath (Join-Path $InstallDir "bin/halo3-odst.exe") -PathType Leaf)) {
            throw "Installer did not complete the update"
        }
    }
    Write-Host "==> Updated to $($Release.tag_name)!"
    exit 10
} catch {
    $Cancelled = $_.Exception -is [OperationCanceledException]
    foreach ($Path in $Targets) {
        try {
            if (Test-Path -LiteralPath $Path) { Remove-Item -LiteralPath $Path -Recurse -Force }
            if ($Backups.Contains($Path)) { Move-Item -LiteralPath $Backups[$Path] -Destination $Path }
        } catch {
            $RestoreFailed = $true
        }
    }
    if ($RestoreFailed) {
        Write-Warning "odst: could not restore all update files. Backups remain in '$TempDir'."
    } elseif ($Cancelled) {
        Write-Host "odst: update cancelled"
    } elseif ($Force) {
        Write-Host "odst: update failed ($($_.Exception.Message))"
    }
    exit $(if ($Cancelled -and $Report -and -not $RestoreFailed) { 14 } else { $InstallFailed })
} finally {
    if ($TempDir -and -not $RestoreFailed) {
        Remove-Item -LiteralPath $TempDir -Recurse -Force -ErrorAction SilentlyContinue
    }
    if ($Lock) { $Lock.Dispose() }
    if ($Cancel) { $Cancel.Dispose() }
}
