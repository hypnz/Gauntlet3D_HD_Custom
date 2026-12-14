$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$codec = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
$ep=[Drawing.Imaging.EncoderParameters]::new(1)
$ep.Param[0]=[Drawing.Imaging.EncoderParameter]::new([Drawing.Imaging.Encoder]::Quality,[long]95)
$base=(Resolve-Path "$PSScriptRoot/../../Verification/73").Path
foreach($sub in 'Previous/1920','Refined/1920','AA/1920','Reflection/1920','Storage/1920','Atmosphere/1920','Actors/1920','Low/1280','Medium/1280','Ultra/1280'){
 Get-ChildItem (Join-Path $base $sub) -Filter *.bmp |ForEach-Object{
 $b=[Drawing.Bitmap]::new($_.FullName)
 try{$b.Save([IO.Path]::ChangeExtension($_.FullName,'jpg'),$codec,$ep)}finally{$b.Dispose()}
 }}
$ep.Dispose()
