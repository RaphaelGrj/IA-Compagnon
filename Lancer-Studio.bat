@echo off
cd /d "%~dp0"
set PYTHONUTF8=1
where python >nul 2>nul || (echo Python 3 est requis : https://www.python.org/downloads/ ^(cocher "Add to PATH"^) & pause & exit /b 1)
python -c "import PIL, numpy, scipy" 2>nul || python -m pip install -r requirements.txt
python studio\server.py
pause
