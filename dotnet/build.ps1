# Builds libewf.dll for x64 and x86, runs the tests of LibEWF.Net and creates the NuGet packages in dotnet\bin\nuget.
# Needs Visual Studio with the C++ workload and vcpkg, and the .NET SDK.
param(
  [string]$Version = '9999.8888.7777',
  [switch]$SkipTests
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$vsWhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = & $vsWhere -latest -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\amd64\MSBuild.exe' | Select-Object -First 1

function Invoke-Tool([string]$Path, [string[]]$Arguments)
{
  & $Path $Arguments
  if ($LASTEXITCODE -ne 0) { throw "$Path failed with exit code $LASTEXITCODE" }
}

foreach ($platform in 'x64', 'Win32')
{
  # The two backslashes: one would escape the closing quote when the path has spaces
  Invoke-Tool $msbuild @("$root\msvscpp\libewf\libewf.vcxproj", '-p:Configuration=Release', "-p:Platform=$platform", "-p:SolutionDir=$root\\", '-v:m', '-nologo', '-m')
}

if (-not $SkipTests)
{
  foreach ($platform in 'x64', 'x86')
  {
    # .NET 8 for x86 is usually not installed
    $framework = if ($platform -eq 'x86') { @('-f', 'net472') } else { @() }
    Invoke-Tool 'dotnet' (@('test', "$PSScriptRoot\LibEWF.Net.Tests", '-c', 'Release', "-p:Platform=$platform") + $framework)
  }
}

foreach ($project in 'LibEWF.Native', 'LibEWF.Net')
{
  Invoke-Tool 'dotnet' @('pack', "$PSScriptRoot\$project", '-c', 'Release', "-p:Version=$Version", '-o', "$PSScriptRoot\bin\nuget")
}
