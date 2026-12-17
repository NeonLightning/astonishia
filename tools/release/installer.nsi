Unicode true
Target amd64-unicode
Name "Astonishia Story Builder"
OutFile "Astonishia-Story-Windows-x86_64.exe"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Astonishia Story"
SetCompressor zlib
Page directory
Page instfiles
Section
  SetOutPath "$INSTDIR"
  File /r "win\*"
  CreateShortcut "$SMPROGRAMS\Astonishia Story.lnk" "$INSTDIR\Astonishia Launcher.exe"
  IfSilent done
  Exec '"$INSTDIR\Astonishia Launcher.exe"'
  done:
SectionEnd
