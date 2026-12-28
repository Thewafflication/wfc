@echo off
rem Notes its folder, says "ready?" and runs a program that takes minutes.
cd >"%2"
<nul set /p x=ready?
ping -n 300 %1 >nul
