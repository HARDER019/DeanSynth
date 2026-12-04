@echo off
echo Building DeanSynth (first run downloads JUCE, takes several minutes)...
cmake -B build -G "Visual Studio 17 2022" || goto :err
cmake --build build --config Release || goto :err
echo.
echo DONE. Your plugin is here:
echo   build\DeanSynth_artefacts\Release\VST3\DeanSynth.vst3
echo Standalone app:
echo   build\DeanSynth_artefacts\Release\Standalone\DeanSynth.exe
pause
exit /b 0
:err
echo BUILD FAILED - copy the error text above and send it to Claude.
pause
exit /b 1
