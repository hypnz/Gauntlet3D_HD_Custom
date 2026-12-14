param([Parameter(Mandatory)][string[]]$Labels)
Add-Type -AssemblyName System.Drawing
$root = Join-Path $PSScriptRoot '../../Verification/72'
foreach ($label in $Labels) {
  Get-ChildItem (Join-Path $root $label) -Filter *.bmp -Recurse | ForEach-Object {
    $b = [Drawing.Bitmap]::new($_.FullName)
    try { $b.Save([IO.Path]::ChangeExtension($_.FullName,'png'),[Drawing.Imaging.ImageFormat]::Png) }
    finally { $b.Dispose() }
  }
}
