@echo off
echo Cerrando kernel_sim.exe si está en ejecución...
taskkill /F /IM kernel_sim.exe >nul 2>&1
exit /b 0