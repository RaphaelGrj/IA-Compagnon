@echo off
rem Porthole Pal - Studio Compagnon (Windows)
setlocal
cd /d "%~dp0"
set PYTHONUTF8=1
title Porthole Pal - Studio

if not exist "studio\server.py" goto nozip

set "PY="
py -3 -c "import venv" >nul 2>nul && set "PY=py -3"
if not defined PY python -c "import venv" >nul 2>nul && set "PY=python"
if not defined PY goto nopython

rem Les bibliotheques vont dans un dossier .venv a cote du Studio : rien n'est modifie ailleurs.
set "VPY=.venv\Scripts\python.exe"
"%VPY%" -c "import pip" >nul 2>nul && goto pret
echo Premier lancement : preparation, internet necessaire, quelques minutes...
%PY% -m venv --clear .venv || goto echec
:pret
"%VPY%" -c "import PIL, numpy, scipy, serial" >nul 2>nul || "%VPY%" -m pip install -r requirements.txt pyserial || goto echec
"%VPY%" studio\server.py
pause
exit /b

:nopython
echo Python 3 n'est pas installe sur cet ordinateur.
where winget >nul 2>nul || goto manuel
choice /c ON /m "L'installer maintenant depuis le catalogue Windows (winget) : O=oui, N=non"
if errorlevel 2 goto manuel
winget install -e --id Python.Python.3.13 --scope user
if errorlevel 1 goto manuel
echo.
echo Python est installe. Ferme cette fenetre, puis relance Lancer-Studio.bat.
pause
exit /b

:manuel
echo Installe Python depuis https://www.python.org/downloads/ en cochant "Add to PATH", puis relance ce fichier.
start "" https://www.python.org/downloads/
pause
exit /b 1

:nozip
echo Le dossier est incomplet. Fais un clic droit sur le zip, "Extraire tout", puis relance depuis le dossier extrait.
pause
exit /b 1

:echec
echo.
echo La preparation a echoue. Verifie ta connexion internet, puis relance.
pause
exit /b 1
