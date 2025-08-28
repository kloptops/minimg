
CXX ?= g++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra

all: minimg

third_party/stb_image.h:
	mkdir -p third_party
	curl -L -o third_party/stb_image.h https://raw.githubusercontent.com/nothings/stb/master/stb_image.h

third_party/stb_image_write.h:
	mkdir -p third_party
	curl -L -o third_party/stb_image_write.h https://raw.githubusercontent.com/nothings/stb/master/stb_image_write.h

minimg: main.cpp image_loader.cpp dds.cpp third_party/stb_image.h third_party/stb_image_write.h
	$(CXX) $(CXXFLAGS) -Ithird_party main.cpp image_loader.cpp dds.cpp -o $@

clean:
	rm -f minimg
