# PC-Werkzeuge für Pfotchi (Linux/macOS, unter Windows z. B. mit WSL oder MSYS2)
#   make test      -> Spiellogik testen
#   make preview   -> Vorschaubilder aller Bildschirme in sim/out/
FW = ../firmware/pfotchi
CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -I$(FW)

all: test preview

test_game: test_game.cpp $(FW)/game.cpp $(FW)/game.h $(FW)/balance.h
	$(CXX) $(CXXFLAGS) -o $@ test_game.cpp $(FW)/game.cpp

preview_bin: preview.cpp $(FW)/*.cpp $(FW)/*.h
	$(CXX) $(CXXFLAGS) -o $@ preview.cpp $(FW)/game.cpp $(FW)/ui.cpp $(FW)/render.cpp $(FW)/canvas.cpp

test: test_game
	./test_game

preview: preview_bin
	mkdir -p out
	./preview_bin
	python3 make_contact_sheet.py

clean:
	rm -rf test_game preview_bin out

.PHONY: all test preview clean
