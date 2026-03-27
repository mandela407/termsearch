# ─────────────────────────────────────────────
#  TermSearch Makefile
#  Requires: g++, libcurl
# ─────────────────────────────────────────────

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
LIBS     = -lcurl
TARGET   = termsearch
SRC      = main.cpp

# ── Default target ────────────────────────────
all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC) $(LIBS)
	@echo ""
	@echo "✅  Build successful! Run with: ./$(TARGET)"
	@echo ""

# ── Install to /usr/local/bin (run as sudo) ───
install: $(TARGET)
	cp $(TARGET) /usr/local/bin/$(TARGET)
	@echo "✅  Installed! You can now run 'termsearch' from anywhere."

# ── Uninstall ─────────────────────────────────
uninstall:
	rm -f /usr/local/bin/$(TARGET)
	@echo "✅  Uninstalled termsearch."

# ── Clean build artifacts ─────────────────────
clean:
	rm -f $(TARGET)
	@echo "🧹  Cleaned."

.PHONY: all install uninstall clean
