param([ValidateSet('Read','Log','Warn')][string]$Signal='Read')
$ErrorActionPreference='Stop'
$cefTargets=Invoke-RestMethod -Uri 'http://127.0.0.1:9333/json/list'
$cefTarget=@($cefTargets)[0]
if ($cefTarget.url -notlike 'file:///C:/Users/pkt10/MamaCityBlender/PackageBuild/Package/Windows/mama/Content/UI/index.html*') { throw 'Unexpected CEF diagnostic target' }
$cefExpression='JSON.stringify({ready:document.readyState,runtime:!!window.abyssRuntime,view:typeof view!=="undefined"?view:null,body:document.body.className,presented:typeof firstStatePresented!=="undefined"?firstStatePresented:null})'
if ($Signal -eq 'Log') { $cefExpression="console.log('ABYSS_UI_READY'); 'sent-log'" }
if ($Signal -eq 'Warn') { $cefExpression="console.warn('ABYSS_UI_READY'); console.warn('ABYSS_UI_PRESENTED'); 'sent-warn'" }
$cefSocket=[System.Net.WebSockets.ClientWebSocket]::new()
$cefCancel=[System.Threading.CancellationTokenSource]::new(10000)
try {
    $cefSocket.ConnectAsync([Uri]$cefTarget.webSocketDebuggerUrl,$cefCancel.Token).GetAwaiter().GetResult()
    $cefPayload=@{id=1;method='Runtime.evaluate';params=@{expression=$cefExpression;returnByValue=$true}} | ConvertTo-Json -Depth 5 -Compress
    $cefBytes=[System.Text.Encoding]::UTF8.GetBytes($cefPayload)
    $cefSocket.SendAsync([ArraySegment[byte]]::new($cefBytes),[System.Net.WebSockets.WebSocketMessageType]::Text,$true,$cefCancel.Token).GetAwaiter().GetResult()
    $cefBuffer=[byte[]]::new(65536)
    $cefResponse=$cefSocket.ReceiveAsync([ArraySegment[byte]]::new($cefBuffer),$cefCancel.Token).GetAwaiter().GetResult()
    if (-not $cefResponse.EndOfMessage) { throw 'Diagnostic response exceeds bounded buffer' }
    [System.Text.Encoding]::UTF8.GetString($cefBuffer,0,$cefResponse.Count)
} finally { $cefSocket.Dispose(); $cefCancel.Dispose() }
