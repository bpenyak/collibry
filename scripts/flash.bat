@echo off

STM32_Programmer_CLI.exe -c port=SWD -ob nDBANK=0 -ob nDBOOT=0 -e all -d colibri_tm.bin 0x8000000 -hardRst

echo Colibri TM mk1 programming completed.

pause