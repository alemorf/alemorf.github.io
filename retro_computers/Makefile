all: comps_js

comps_js: make_comps_js
	./make_comps_js

make_comps_js: make_comps_js.cpp
	g++ --std=c++17 -omake_comps_js make_comps_js.cpp

clean:
	rm make_comps_js

format:
	cp clang_format_cpp .clang-format
	clang-format -i make_comps_js.cpp
	rm .clang-format