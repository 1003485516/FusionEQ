param([string]$Juce=$env:JUCE_ROOT,[string]$AAXSdk=$env:AAX_SDK_PATH,[switch]$Install,[switch]$Generic,[switch]$Sign,[string]$PacePassword=$env:PACE_SIGN_PASSWORD)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 if(!$Juce){
   foreach($dir in @("$PSScriptRoot\JUCE","C:\JUCE","D:\JUCE","$HOME\Documents\JUCE","$HOME\Desktop\JUCE","$HOME\Downloads\JUCE")){
     if(Test-Path -LiteralPath "$dir\modules\juce_core\juce_core.h"){$Juce=$dir;break}
   }
 }
 if(!$Juce){$Juce=(Read-Host 'JUCE source folder').Trim('"')}
 if(!(Test-Path -LiteralPath "$Juce\CMakeLists.txt")){throw 'Missing JUCE CMakeLists.txt'}
 $cm=(Get-Command cmake.exe -ErrorAction SilentlyContinue).Source
 if(!$cm){
   $vswhere=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
   if(Test-Path $vswhere){
     $vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
     $cm="$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
   }
 }
 if(!$cm -or !(Test-Path $cm)){throw 'Install Visual Studio C++ Desktop with CMake tools.'}
 # AAX SDK: explicit arg, env, or the local FusionEQ checkout
 if(!$AAXSdk){
   foreach($dir in @("$PSScriptRoot\AAX_SDK","E:\FusionEQ\sdk\AAX_SDK","E:\FusionEQ\sdk\aax-sdk-2-8-0\aax-sdk-2-8-0","C:\AAX_SDK","D:\AAX_SDK")){
     if(Test-Path -LiteralPath "$dir\Interfaces\AAX.h"){$AAXSdk=$dir;break}
   }
 }
 $panel='ON'
 if($Generic){$panel='OFF'}
 $cfg=@('-S','.','-B','build','-A','x64',"-DOH_JUCE=$Juce","-DOH_PANEL=$panel")
 if($AAXSdk -and (Test-Path -LiteralPath "$AAXSdk\Interfaces\AAX.h")){$cfg+="-DAAX_SDK_PATH=$AAXSdk"}
 & $cm @cfg
 if($LASTEXITCODE){throw 'Configure failed'}
 & $cm --build build --config Release --target OhTest
 if($LASTEXITCODE){throw 'Test build failed'}
 & '.\build\Release\OhTest.exe'
 if($LASTEXITCODE){throw "DSP test failed: $LASTEXITCODE"}
 & $cm --build build --config Release --target OhEq_VST3
 if($LASTEXITCODE){throw 'VST3 build failed'}
 $bundle='build\OhEq_artefacts\Release\VST3\OH EQP-1A.vst3'
 if(!(Test-Path -LiteralPath "$bundle\Contents\x86_64-win\OH EQP-1A.vst3")){throw 'Missing VST3 binary'}
 $aaxBundle=$null
 if($AAXSdk -and (Test-Path -LiteralPath "$AAXSdk\Interfaces\AAX.h")){
   & $cm --build build --config Release --target OhEq_AAX
   if($LASTEXITCODE){throw 'AAX build failed'}
   $aaxBundle='build\OhEq_artefacts\Release\AAX\OH EQP-1A.aaxplugin'
   if(!(Test-Path -LiteralPath "$aaxBundle\Contents\x64\OH EQP-1A.aaxplugin")){throw 'Missing AAX binary'}
   if($Sign){
     $w='C:\Program Files\PACEAntiPiracy\Eden\Fusion\Versions\6\bin\wraptool.exe'
     $signArgs=@('sign','--verbose','--account','87006935','--wcguid','42DE8C00-DA61-11F1-B4E4-00505692AD3E',
       '--signid','66B080E2C066EBC0E655A0D337CBB52B4EA8AA21','--in',$aaxBundle,'--out',$aaxBundle,'--autoinstall','off')
     if($PacePassword){$signArgs+=@('--password',$PacePassword)}
     & $w @signArgs
     if($LASTEXITCODE){throw 'PACE wraptool sign failed'}
     & $w verify --verbose --in "$aaxBundle\Contents\x64\OH EQP-1A.aaxplugin"
     if($LASTEXITCODE){throw 'PACE verify failed'}
   }
 }
 $out="OH-EQP1A-Win64-$([guid]::NewGuid().ToString('N').Substring(0,8)).zip"
 $stage=Join-Path $PSScriptRoot "stage_$([guid]::NewGuid().ToString('N').Substring(0,6))"
 [void][IO.Directory]::CreateDirectory($stage)
 Copy-Item -LiteralPath $bundle -Destination $stage -Recurse
 if($aaxBundle){Copy-Item -LiteralPath $aaxBundle -Destination $stage -Recurse}
 Compress-Archive -LiteralPath (Join-Path $stage '*') -DestinationPath $out
 Remove-Item -LiteralPath $stage -Recurse -Force
 Write-Host "Built $PSScriptRoot\$out"
 if($Install){
   $dest="$env:LOCALAPPDATA\Programs\Common\VST3"
   if(Test-Path -LiteralPath "$dest\OH EQP-1A.vst3"){throw 'An existing VST3 copy was found. No files replaced.'}
   [void][IO.Directory]::CreateDirectory($dest)
   Copy-Item -LiteralPath $bundle -Destination $dest -Recurse
   Write-Host "Installed VST3 in $dest"
   if($aaxBundle){
     $aaxDest='C:\Program Files\Common Files\Avid\Audio\Plug-Ins'
     if(Test-Path -LiteralPath "$aaxDest\OH EQP-1A.aaxplugin"){throw 'An existing AAX copy was found. No files replaced.'}
     [void][IO.Directory]::CreateDirectory($aaxDest)
     Copy-Item -LiteralPath $aaxBundle -Destination $aaxDest -Recurse
     Write-Host "Installed AAX in $aaxDest"
   }
 }
} finally {Pop-Location}
