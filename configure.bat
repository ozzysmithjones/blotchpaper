REM call vcvarsall.bat x64
REM cl is the windows compiler.
cmake -S . -B ./build -G Ninja ^
   -DCMAKE_BUILD_TYPE=Debug ^
	-DCMAKE_MAKE_PROGRAM=ninja ^
	-DCMAKE_C_COMPILER=gcc ^
	-DCMAKE_CXX_COMPILER=gcc ^
	-DCMAKE_EXPORT_COMPILE_COMMANDS=ON

