param([string]$Endpoint='http://127.0.0.1:8000/mcp', [switch]$Configure)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$uri = [Uri]$Endpoint
if ($uri.Scheme -ne 'http' -or $uri.Host -ne '127.0.0.1' -or $uri.AbsolutePath -ne '/mcp') { throw 'Expected the local Unreal MCP endpoint.' }
$headers = @{Accept='application/json, text/event-stream'}
$id = 0
function Invoke-Mcp($Method, $Params, [switch]$Notification) {
    $body = @{jsonrpc='2.0'; method=$Method; params=$Params}
    if (!$Notification) { $script:id++; $body.id=$script:id }
    $response = Invoke-WebRequest -Uri $uri -Method Post -ContentType 'application/json' -Headers $headers -TimeoutSec 20 -Body ($body | ConvertTo-Json -Depth 16 -Compress)
    if ($Notification) { return }
    if ($response.Headers['Mcp-Session-Id']) { $headers['Mcp-Session-Id'] = [string]($response.Headers['Mcp-Session-Id'] | Select-Object -First 1) }
    $payload = $response.Content
    if ($payload -match '(?m)^data: (.+)$') { $payload=$Matches[1] }
    $message = ConvertFrom-Json $payload -AsHashtable
    if ($message.error -or $message.result.isError) { throw ($message | ConvertTo-Json -Depth 16 -Compress) }
    return $message.result
}
$hello = Invoke-Mcp 'initialize' @{protocolVersion='2025-11-25';capabilities=@{};clientInfo=@{name='FormOffice';version='1.0'}}
$headers['MCP-Protocol-Version'] = $hello.protocolVersion
Invoke-Mcp 'notifications/initialized' @{} -Notification
$tools = Invoke-Mcp 'tools/list' @{}
$toolsets = Invoke-Mcp 'tools/call' @{name='list_toolsets';arguments=@{}}
$assets = Invoke-Mcp 'tools/call' @{name='describe_toolset';arguments=@{toolset_name='editor_toolset.toolsets.asset.AssetTools'}}
$assetToolset = 'editor_toolset.toolsets.asset.AssetTools'
function Invoke-Asset($Name, $Arguments) {
    Invoke-Mcp 'tools/call' @{name='call_tool';arguments=@{toolset_name=$assetToolset;tool_name=$Name;arguments=$Arguments}}
}
$read = Invoke-Asset 'get_dependencies' @{asset_path='/Game/Maps/L_MainOffice'}
$file = Join-Path $root 'Saved/FormMcpProbe.txt'
$write = Invoke-Asset 'write_file' @{file_path=$file;content='Form Office MCP round trip'}
$roundtrip = Invoke-Asset 'read_file' @{file_path=$file}
if (($roundtrip | ConvertTo-Json -Depth 10) -notmatch 'Form Office MCP round trip') { throw 'Round trip did not return the expected text.' }
$probe = @{Initialize=$hello;Tools=$tools;Toolsets=$toolsets;Assets=$assets;MapInspection=$read;Write=$write;RoundTrip=$roundtrip}
$probe | ConvertTo-Json -Depth 40 | Set-Content -Encoding utf8 (Join-Path $root 'TestArtifacts/MCP_Probe.json')
if ($Configure) {
    $config = Join-Path $root '.codex/config.toml'
    if (Test-Path $config) {
        if (Get-Content $config | Select-String '^[mcp_servers.unreal-mcp]$') { throw 'Existing Unreal entry. Check the URL before editing.' }
    }
    New-Item -ItemType Directory -Force (Split-Path $config) | Out-Null
    Add-Content -LiteralPath $config -Value "`n[mcp_servers.unreal-mcp]`nurl = `"$Endpoint`"`n"
}
$probe.Toolsets | ConvertTo-Json -Depth 5
