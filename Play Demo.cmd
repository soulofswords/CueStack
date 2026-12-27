@echo off
start "" "%~dp0..\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0CueStack.uproject" -ModelContextProtocolPort=18192 -game -CueDemo -windowed -ResX=1600 -ResY=900
