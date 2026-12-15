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
# -Repair checks installed files offline (21 = intact). Only a mismatch
# downloads the exact installed release, even if the channel has moved on.
# -CheckOnly (with -Report) only looks: when a newer release that this copy could install exists it prints
# LATEST and "NOTES <the release notes as plain text, UTF-8, in base64>", and exits with 20.
#
# The public beta. Anyone can follow it: -Channel beta. Its builds are the repository's pre-releases, tagged
# vX.Y.Z-beta.<n>. A copy that follows the beta gets the newest of them, or the release once the release has
# gone past them (the beta became a release). Without -Channel a copy follows the releases only, and a copy
# that runs a beta build is moved back to the release.
param(
    [Parameter(Mandatory = $true)]
    [string]$InstallDir,

    [string]$CurrentVersion = "unknown",
    [string]$Repo = "madebyjordan/odst-reloaded",
    [switch]$Force,
    [switch]$Report,
    [switch]$CheckOnly,
    [switch]$Repair,
    [switch]$UpgradeReloaded,
    [string]$GameData,
    [string]$GameProfiles,
    [string]$CancelEvent,
    [string]$Channel = ""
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

# The standalone Upgrade button is the only caller. This mode is independent of
# the game's release channel, repair logic and automatic update checks.
function ConvertFrom-LauncherPointer([string]$Text) {
    $Fields = [regex]::Match($Text, '\A([0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}) ([1-9][0-9]{0,8}) ([a-f0-9]{64})\r?\n?\z')
    if (-not $Fields.Success) { throw 'Invalid launcher update information.' }
    $Version = [version]$Fields.Groups[1].Value
    $Size = [long]$Fields.Groups[2].Value
    if ($Version.ToString() -cne $Fields.Groups[1].Value -or $Version -lt [version]'1.1.0' -or $Size -gt 160MB) {
        throw 'Unsupported launcher update.'
    }
    return [pscustomobject]@{ Version = $Version; Size = $Size; Hash = $Fields.Groups[3].Value }
}

function New-LauncherClient {
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    Add-Type -AssemblyName System.Net.Http
    return [Net.Http.HttpClient]::new()
}

function Save-LauncherBundle([string]$Destination) {
    $Url = 'https://github.com/madebyjordan/halo-reloaded-launcher/releases/download/halo-reloaded/HaloReloaded-Setup.exe'
    $Client = New-LauncherClient
    $Pointer = $Reply = $InputStream = $OutputStream = $null
    try {
        $Client.DefaultRequestHeaders.UserAgent.ParseAdd('Halo-Reloaded-upgrade/1.1')
        $Client.Timeout = [TimeSpan]::FromSeconds(20)
        $Client.MaxResponseContentBufferSize = 256
        $Pointer = $Client.GetAsync("$Url.update").GetAwaiter().GetResult()
        [void]$Pointer.EnsureSuccessStatusCode()
        if ($Pointer.RequestMessage.RequestUri.Scheme -ne 'https') { throw 'Unexpected launcher channel.' }
        $Release = ConvertFrom-LauncherPointer ($Pointer.Content.ReadAsStringAsync().GetAwaiter().GetResult())
        Stop-IfCancelled
        Send-Report "LATEST $($Release.Version)"
        $Reply = $Client.GetAsync($Url, [Net.Http.HttpCompletionOption]::ResponseHeadersRead).GetAwaiter().GetResult()
        [void]$Reply.EnsureSuccessStatusCode()
        if ($Reply.RequestMessage.RequestUri.Scheme -ne 'https' -or
            ($Reply.Content.Headers.ContentLength -and $Reply.Content.Headers.ContentLength -ne $Release.Size)) {
            throw 'Unexpected launcher download.'
        }
        $InputStream = $Reply.Content.ReadAsStreamAsync().GetAwaiter().GetResult()
        $OutputStream = [IO.File]::Open($Destination, 'CreateNew', 'Write', 'None')
        $Buffer = New-Object byte[] 65536
        $Done = [long]0
        $Percent = -1
        while ($true) {
            Stop-IfCancelled
            $Read = $InputStream.ReadAsync($Buffer, 0, $Buffer.Length)
            if (-not $Read.Wait(45000)) { throw 'Launcher download timed out.' }
            $Count = $Read.Result
            if (-not $Count) { break }
            $Done += $Count
            if ($Done -gt $Release.Size) { throw 'Unexpected launcher size.' }
            $OutputStream.Write($Buffer, 0, $Count)
            $ProgressValue = [int][Math]::Floor(92 * $Done / $Release.Size)
            if ($ProgressValue -ne $Percent) {
                $Percent = $ProgressValue
                Send-Report "PROGRESS $Percent Downloading Halo Reloaded $($Release.Version)"
            }
        }
        $OutputStream.Dispose()
        if ($Done -ne $Release.Size -or (Get-FileHash -LiteralPath $Destination -Algorithm SHA256).Hash -ne $Release.Hash) {
            throw 'The launcher download could not be verified.'
        }
        return $Release.Version
    } finally {
        if ($OutputStream) { $OutputStream.Dispose() }
        if ($InputStream) { $InputStream.Dispose() }
        if ($Reply) { $Reply.Dispose() }
        if ($Pointer) { $Pointer.Dispose() }
        $Client.Dispose()
    }
}

function New-LauncherStartInfo([string]$Path, [string]$Arguments) {
    $Info = [Diagnostics.ProcessStartInfo]::new($Path, $Arguments)
    $Info.UseShellExecute = $false
    $Info.WorkingDirectory = [IO.Path]::GetDirectoryName($Path)
    if ($GameData) { $Info.EnvironmentVariables['ODST_DATA'] = $GameData }
    if ($GameProfiles) { $Info.EnvironmentVariables['ODST_PROFILES'] = $GameProfiles }
    return $Info
}

function Start-LauncherHandoff([string]$Path, [string]$Arguments) {
    $Process = [Diagnostics.Process]::Start((New-LauncherStartInfo $Path $Arguments))
    try {
        if (-not $Process.WaitForExit(90000) -or $Process.ExitCode -ne 0) { throw 'Launcher handoff failed.' }
    } finally { $Process.Dispose() }
}

function Install-ReloadedLauncher([string]$App) {
    $Entry = [IO.Path]::GetFullPath((Join-Path $InstallDir 'Halo3ODST.exe'))
    if (-not [IO.File]::Exists($Entry) -or $Entry.Contains('"')) { throw 'Cannot locate the standalone launcher.' }
    $Bundle = Join-Path $App 'HaloReloaded.exe'
    $Marker = Join-Path $App '.halo-reloaded'
    $Receipt = Join-Path $App '.launcher-version'
    $Installed = $null
    $Temp = $null
    try {
        if (-not ([IO.File]::Exists($Bundle) -and [IO.File]::Exists($Marker) -and [IO.File]::Exists($Receipt) -and
            [IO.FileInfo]::new($Marker).Length -lt 128 -and [IO.FileInfo]::new($Receipt).Length -lt 64 -and
            [IO.File]::ReadAllText($Marker) -ceq 'Halo Reloaded launcher 1' -and
            [version]::TryParse([IO.File]::ReadAllText($Receipt), [ref]$Installed) -and $Installed -ge [version]'1.1.0')) {
            $Temp = Join-Path ([IO.Path]::GetTempPath()) ('HaloReloaded-' + [Guid]::NewGuid().ToString('N') + '.exe')
            $Bundle = $Temp
            $Version = Save-LauncherBundle $Bundle
            Stop-IfCancelled
            Start-LauncherHandoff $Bundle "--check-package $Version"
        }
        Stop-IfCancelled
        Send-Report 'INSTALLING'
        Send-Report 'PROGRESS 96 Linking existing games and profiles'
        Start-LauncherHandoff $Bundle ('--upgrade-from odst "' + $Entry + '"')
    } finally {
        if ($Temp -and [IO.File]::Exists($Temp)) { Remove-Item -LiteralPath $Temp -Force -ErrorAction SilentlyContinue }
    }
}

if ($UpgradeReloaded) {
    if (-not $Report -or $CheckOnly -or $Repair) { exit 12 }
    try {
        $App = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'Programs\Halo Reloaded\launcher'
        Install-ReloadedLauncher $App
        exit 23
    }
    catch [OperationCanceledException] { exit 14 }
    catch { exit 12 }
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

function Test-ProgramFiles([string]$Root) {
    try {
        $Lines = @(Get-Content -LiteralPath (Join-Path $Root 'bin/files.sha256') -Encoding UTF8)
        if ($Lines.Count -lt 2 -or $Lines[-1] -cne 'END') { return $false }
        $Seen = @{}
        foreach ($Line in $Lines[0..($Lines.Count - 2)]) {
            if ($Line -cnotmatch '^([a-f0-9]{64})  (Halo3ODST\.exe|VERSION|SHADER_ABI|BUILD_MANIFEST\.txt|recomplauncher\.json|bin/(?:[\w.-]+/)*[\w.-]+)$') { return $false }
            $Name = $Matches[2]
            $Expected = $Matches[1]
            if ($Name.Contains('..') -or $Seen[$Name]) { return $false }
            $Seen[$Name] = $true
            if ((Get-FileHash -LiteralPath (Join-Path $Root $Name) -Algorithm SHA256).Hash -ne $Expected) { return $false }
        }
        foreach ($Required in 'Halo3ODST.exe','VERSION','SHADER_ABI','BUILD_MANIFEST.txt','recomplauncher.json',
                 'bin/halo3-odst.exe','bin/update.ps1',
                 'bin/xiso.exe','bin/xex2pe.exe','bin/shaderpack.exe') {
            if (-not $Seen[$Required]) { return $false }
        }
        return $true
    } catch { return $false }
}

if ($Repair) {
    if (Test-ProgramFiles $InstallDir) { exit 21 }
    if ($CurrentVersion -cnotmatch '^v?\d+\.\d+\.\d+(-beta\.\d+)?$') { exit 13 }
    Send-Report "PROGRESS 0 Restoring damaged program files"
}
$LocalVersion = Get-BuildVersion $CurrentVersion
if ($null -eq $LocalVersion) { exit $(if ($Report) { 13 } else { 0 }) }
if ($Channel -cne 'beta') { $Channel = "" }
if ($env:ODST_UPDATE_REPO) { $Repo = $env:ODST_UPDATE_REPO }
$ApiUrl = if ($env:ODST_UPDATE_API_URL) {
    $env:ODST_UPDATE_API_URL
} elseif ($Repair) {
    "https://api.github.com/repos/$Repo/releases/tags/$CurrentVersion"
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
    if ($Repair) { return Get-WebPackage $CurrentVersion }
    $Page = Get-Page ([uri]"$WebUrl/releases/latest") 'text/html'
    if (-not $Page) { return $null }
    $Match = [regex]::Match($Page.Location, '/releases/tag/(v?[0-9]+\.[0-9]+\.[0-9]+)\z')
    if (-not $Match.Success) { return $null }
    return Get-WebPackage $Match.Groups[1].Value
}

function Get-WebPackage([string]$Tag) {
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

# The newest build of the public beta: the repository's pre-releases tagged vX.Y.Z-beta.<n> that have the
# Windows files. ODST_UPDATE_BETA_API_URL names another list of releases, for tests; a release list given by
# ODST_UPDATE_API_URL is otherwise the only source, and the beta is then read from ODST_UPDATE_WEB_URL alone.
$BetaApiUri = $null
$BetaApiUrl = if ($env:ODST_UPDATE_BETA_API_URL) {
    $env:ODST_UPDATE_BETA_API_URL
} elseif (-not $env:ODST_UPDATE_API_URL) {
    "https://api.github.com/repos/$Repo/releases?per_page=20"
}
if ($BetaApiUrl -and (-not [uri]::TryCreate($BetaApiUrl, [UriKind]::Absolute, [ref]$BetaApiUri) -or
        ($BetaApiUri.Scheme -ne 'https' -and $BetaApiUri.Scheme -ne 'http'))) {
    $BetaApiUri = $null
}

function Test-WindowsPackage($Candidate) {
    $Names = @($Candidate.assets | ForEach-Object { [string]$_.name })
    foreach ($Name in "Halo3ODST-Setup.exe", "Halo3ODST-Windows-Portable.zip") {
        if ($Names -ccontains $Name -and $Names -ccontains "$Name.sha256") { return $true }
    }
    return $false
}

# The newest beta build in the API's list of releases, with how it was read. $false when the list has none,
# nothing when it could not be read.
function Get-ApiBeta {
    if (-not $BetaApiUri) { return $null }
    $BetaToken = if ($BetaApiUri.Scheme -eq 'https' -and $BetaApiUri.Host -eq 'api.github.com' -and $BetaApiUri.IsDefaultPort) { $Token }
    $Page = Get-Page $BetaApiUri 'application/vnd.github+json' $BetaToken -Follow
    if (-not $Page -or -not $Page.Ok) { return $null }
    $List = $null
    # Windows PowerShell gives a list read from JSON as one object: foreach goes through its items.
    try { $List = $Page.Text | ConvertFrom-Json } catch { return $null }
    $Best = $null
    $BestVersion = $null
    foreach ($Candidate in $List) {
        if (-not $Candidate -or $Candidate.draft -or -not $Candidate.prerelease) { continue }
        $Version = Get-BuildVersion ([string]$Candidate.tag_name)
        if ($null -eq $Version -or $Version.Line -cne 'beta' -or -not (Test-WindowsPackage $Candidate)) { continue }
        if ($null -eq $BestVersion -or (Test-Ahead $Version $BestVersion)) {
            $Best = $Candidate
            $BestVersion = $Version
        }
    }
    if (-not $Best) { return $false }
    return [pscustomobject]@{ Release = $Best; Version = $BestVersion; Token = $BetaToken; Http = $BetaApiUri.Scheme -eq 'http' }
}

# The same from the website, whose feed of releases has the pre-releases too. A beta build's files sit at
# addresses made of its tag and the file's name, like a release's.
function Get-WebBeta {
    if (-not $WebUri) { return $null }
    $Page = Get-Page ([uri]"$WebUrl/releases.atom") 'application/atom+xml'
    if (-not $Page -or -not $Page.Ok) { return $null }
    $Tag = $null
    $BestVersion = $null
    foreach ($Found in [regex]::Matches($Page.Text, '/releases/tag/(v?[0-9]+\.[0-9]+\.[0-9]+-beta\.[0-9]{1,5})"')) {
        $Version = Get-BuildVersion $Found.Groups[1].Value
        if ($null -ne $Version -and ($null -eq $BestVersion -or (Test-Ahead $Version $BestVersion))) {
            $Tag = $Found.Groups[1].Value
            $BestVersion = $Version
        }
    }
    if (-not $Tag) { return $false }
    $Assets = foreach ($Name in @("Halo3ODST-Setup.exe", "Halo3ODST-Setup.exe.sha256",
            "Halo3ODST-Windows-Portable.zip", "Halo3ODST-Windows-Portable.zip.sha256")) {
        [pscustomobject]@{ name = $Name; browser_download_url = "$WebUrl/releases/download/$Tag/$Name"; size = 0 }
    }
    $Release = [pscustomobject]@{ tag_name = $Tag; assets = @($Assets); body = ""; from_web = $true }
    return [pscustomobject]@{ Release = $Release; Version = $BestVersion; Token = $null; Http = $WebUri.Scheme -eq 'http' }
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

# A copy that follows the beta: its newest build, unless the release has gone past it. When the betas could
# not be read nothing is done, or a copy on a beta build would be taken back to the release.
if ($Channel -and -not $Repair) {
    $Beta = Get-ApiBeta
    if ($null -eq $Beta) { $Beta = Get-WebBeta }
    if ($null -eq $Beta) { exit $CheckFailed }
    if ($Beta -and ($null -eq $LatestVersion -or (Test-Ahead $Beta.Version $LatestVersion))) {
        $Release = $Beta.Release
        $LatestVersion = $Beta.Version
        $Token = $Beta.Token
        $AllowHttp = $Beta.Http
    }
}
if (-not $Release) { exit $CheckFailed }

# Only a release, or a build of the line this copy follows, is ever installed.
if ($Repair) {
    if ($Release.tag_name -cne $CurrentVersion) { exit $CheckFailed }
} elseif ($null -eq $LatestVersion -or ($LatestVersion.Line -ne '' -and $LatestVersion.Line -ne $Channel) -or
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
if (-not $Repair -and (Test-Path -LiteralPath (Join-Path $InstallDir "Uninstall.exe") -PathType Leaf)) {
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
    if ($Token) {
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

    if (-not $Repair) {
        $InstalledVersion = Get-BuildVersion (Get-Content -LiteralPath $VersionPath -Raw).Trim()
        if ($null -eq $InstalledVersion -or -not (Test-Replaces $InstalledVersion $LatestVersion)) { exit 0 }
    }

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
        if ($Repair -and ((Get-Content -LiteralPath (Join-Path $SourceRoot "VERSION") -Raw).Trim() -cne $CurrentVersion -or
            -not (Test-ProgramFiles $SourceRoot))) { exit $InstallFailed }

        # The zip carries portable.txt, which makes a folder portable (.\userdata, .\userdata\profiles). A folder
        # without it uses the installed defaults (%LOCALAPPDATA%\halo3-odst and halo-profiles): it keeps them, or the
        # update would start it over with a new Player 1 and default settings.
        $KeepInstalledDefaults = -not (Test-Path -LiteralPath (Join-Path $InstallDir "portable.txt") -PathType Leaf)
        $Entries = Get-ChildItem -LiteralPath $SourceRoot |
            Where-Object { -not $Repair -or $_.Name -in 'Halo3ODST.exe','bin','VERSION','SHADER_ABI','BUILD_MANIFEST.txt','recomplauncher.json' } |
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
    if ($Repair -and -not (Test-ProgramFiles $InstallDir)) { throw "Repair verification failed" }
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
