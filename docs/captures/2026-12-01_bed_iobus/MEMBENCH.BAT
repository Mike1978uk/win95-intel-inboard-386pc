@echo off
start /w C:\M8MEM.EXE %1-before
start /w C:\M8BENCH.EXE %1
start /w C:\M8MEM.EXE %1-after
