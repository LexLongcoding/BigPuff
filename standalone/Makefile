UI_TYPE = opengl
include ../dpf/Makefile.base.mk
NAME = ../bin/BigPuffStandalone$(APP_EXT)
FLAGS = $(BUILD_CXX_FLAGS) -std=gnu++17 -O3 -fno-finite-math-only -I../dpf/dgl -I../dpf/distrho $(DGL_FLAGS) $(OPENGL_FLAGS) -DDGL_OPENGL -DHAVE_OPENGL
LIBS = ../dpf/build/libdgl-opengl.a $(OPENGL_LIBS) $(DGL_SYSTEM_LIBS) $(LINK_FLAGS)
ifeq ($(WINDOWS),true)
LIBS += -lole32 -mwindows -static
endif
ifeq ($(LINUX),true)
LIBS += -ldl -lpthread -lm
endif
ifeq ($(MACOS),true)
LIBS += -framework CoreFoundation -framework CoreAudio -framework AudioToolbox
endif
all: $(NAME)
$(NAME): Main.cpp ../dsp/*.h ../ui/*.h
	mkdir -p ../bin
	$(CXX) $< $(FLAGS) -o $@ $(LIBS)
