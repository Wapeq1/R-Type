CPP_SRCS := $(wildcard *.cpp)
EXES := $(CPP_SRCS:.cpp=)
CXX := g++

# Project root relative to this Makefile
PROJECT_ROOT := ../src

# Common sources used by all tests
COMMON_SRCS := \
	$(PROJECT_ROOT)/Tools/Network/ServerNetworkService/ServerNetworkService.cpp \
	$(PROJECT_ROOT)/Tools/Network/ClientNetworkService/ClientNetworkService.cpp \
	$(PROJECT_ROOT)/Tools/Network/Serializer/Serializer.cpp \
	$(PROJECT_ROOT)/Tools/Log/Logger.cpp

# Optional modules (comment out if not present)
# COMMON_SRCS += \
# 	$(PROJECT_ROOT)/Tools/Network/Lobby/LobbyServer/LobbyServer.cpp \
# 	$(PROJECT_ROOT)/Tools/Network/Lobby/Room/Room.cpp

# Includes
INCLUDES := -I$(PROJECT_ROOT) -I$(PROJECT_ROOT)/Tools -I$(PROJECT_ROOT)/Tools/Network -I$(PROJECT_ROOT)/Tools/Log -I$(PROJECT_ROOT)/Tools/Network/Serializer -I$(PROJECT_ROOT)/Tools/Network/ClientNetworkService -I$(PROJECT_ROOT)/Tools/Network/ServerNetworkService

# Compiler flags
CXXFLAGS := -std=c++17 -O2 -g -pthread $(INCLUDES)

all: $(EXES)

%: %.cpp
	$(CXX) $< $(COMMON_SRCS) $(CXXFLAGS) -o $@

clean:
	rm -f $(EXES)

fclean: clean

re: fclean all