@ECHO OFF
REM ========================================================================
REM  libcassette Test Runner
REM
REM  Executes all unit tests and reports results
REM ========================================================================

ECHO -----------------------------------------------------------------------
ECHO  libcassette Test Suite
ECHO -----------------------------------------------------------------------
ECHO.

REM Change to tests directory
CD TESTS
IF ERRORLEVEL 1 GOTO NOTESTS

ECHO Running TVER.EXE (Version tests)...
TVER.EXE
IF ERRORLEVEL 1 GOTO FAIL1

ECHO Running TOPEN.EXE (Open/Close tests)...
TOPEN.EXE
IF ERRORLEVEL 1 GOTO FAIL2

ECHO Running TRW.EXE (Read/Write tests)...
TRW.EXE
IF ERRORLEVEL 1 GOTO FAIL3

ECHO Running TERR.EXE (Error handling tests)...
TERR.EXE
IF ERRORLEVEL 1 GOTO FAIL4

ECHO Running TEOF.EXE (EOF detection tests)...
TEOF.EXE
IF ERRORLEVEL 1 GOTO FAIL5

REM Return to parent directory
CD ..

ECHO -----------------------------------------------------------------------
ECHO  ALL TESTS PASSED
ECHO -----------------------------------------------------------------------
GOTO END

:FAIL1
CD ..
GOTO TESTFAIL

:FAIL2
CD ..
GOTO TESTFAIL

:FAIL3
CD ..
GOTO TESTFAIL

:FAIL4
CD ..
GOTO TESTFAIL

:FAIL5
CD ..
GOTO TESTFAIL

:TESTFAIL
ECHO -----------------------------------------------------------------------
ECHO  SOME TESTS FAILED
ECHO -----------------------------------------------------------------------
GOTO END

:NOTESTS
ECHO ERROR: tests directory not found
GOTO END

:END

