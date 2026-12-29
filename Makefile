# make plugin-mac  ->  bin/Octaform.vst3 und bin/Octaform.app (Intel + Apple Silicon)
JOBS := $(shell sysctl -n hw.ncpu 2>/dev/null || nproc)
ARCHS ?= arm64;x86_64

.PHONY: plugin-mac clean

plugin-mac:
	CMAKE="$$(bash installer/find-cmake.sh)" && "$$CMAKE" -S . -B build-mac -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=$(ARCHS)"
	CMAKE="$$(bash installer/find-cmake.sh)" && "$$CMAKE" --build build-mac --parallel $(JOBS) --target okta_tests Octaform_VST3 Octaform_Standalone
	./build-mac/okta_tests
	rm -rf bin && mkdir -p bin
	cp -R build-mac/Octaform_artefacts/Release/VST3/Octaform.vst3 bin/
	cp -R build-mac/Octaform_artefacts/Release/Standalone/Octaform.app bin/

clean:
	rm -rf build-mac bin
