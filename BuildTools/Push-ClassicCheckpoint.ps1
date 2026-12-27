# Run from a reviewed, locally committed Classic checkout. Never stage, sign or tag.
[CmdletBinding(SupportsShouldProcess)]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$branch = 'development-8.2.6'
$ref = "refs/heads/$branch"
$allowed = 'https://github.com/darylbwickham-design/OvertimeClassic'

function Invoke-ClassicGit {
    param([string[]] $GitArguments)
    $result = & git -C $root @GitArguments
    if ($LASTEXITCODE -ne 0) { throw "Git failed ($LASTEXITCODE). No checkpoint confirmed." }
    return $result
}

function Get-ClassicTip {
    $lines = @(Invoke-ClassicGit @('ls-remote', '--exit-code', '--refs', $remote, $ref))
    if ($lines.Count -ne 1 -or $lines[0] -cnotmatch ('^([0-9a-f]{40})\s+' + [regex]::Escape($ref) + '$')) {
        throw 'Unexpected development branch response.'
    }
    return $Matches[1]
}

if ((Invoke-ClassicGit @('symbolic-ref', '--quiet', 'HEAD')) -cne $ref) {
    throw "Check out $branch before saving a checkpoint."
}
$remotes = @(Invoke-ClassicGit @('remote'))
$remote = if ('classic' -cin $remotes) { 'classic' } elseif ('origin' -cin $remotes) { 'origin' } else {
    throw 'No Classic remote is configured.'
}
$urls = @(Invoke-ClassicGit @('remote', 'get-url', '--all', $remote))
$pushUrls = @(Invoke-ClassicGit @('remote', 'get-url', '--push', '--all', $remote))
if ($urls.Count -ne 1 -or $pushUrls.Count -ne 1 -or
    $urls[0] -cnotin @($allowed, "$allowed.git") -or $pushUrls[0] -cnotin @($allowed, "$allowed.git")) {
    throw 'Both fetch and push must point only to the OvertimeClassic HTTPS repository.'
}
$head = Invoke-ClassicGit @('rev-parse', '--verify', 'HEAD^{commit}')
$previous = Get-ClassicTip
if ($previous -ceq $head) {
    Write-Output "OvertimeClassic $branch is already at $head"
    return
}
& git -C $root merge-base --is-ancestor $previous $head
if ($LASTEXITCODE -ne 0) {
    throw "Cannot verify a fast-forward. Fetch $remote $branch and reconcile the history first."
}
if ($PSCmdlet.ShouldProcess("$allowed $branch", "Push $previous to $head")) {
    Invoke-ClassicGit @('-c', 'push.followTags=false', '-c', "remote.$remote.mirror=false",
        'push', '--porcelain', '--recurse-submodules=no', $remote, ("${head}:$ref"))
    if ((Get-ClassicTip) -cne $head) { throw 'The GitHub branch did not match the local checkpoint.' }
    Write-Output "Verified OvertimeClassic $branch at $head"
}
