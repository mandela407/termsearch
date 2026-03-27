# TermSearch — Terminal Search Engine (C++)

A fully functional search engine that runs in your system terminal.
Powered by the **DuckDuckGo Instant Answers API** — no API key needed.

```
  _____ ____  ____  __  __ ____  _____ _    ____   ____ _   _
 |_   _| ___||  _ \|  \/  / ___|| ____| |  / ___| / ___| | | |
   | | |___ \| |_) | |\/| \___ \|  _| | |  \___ \| |   | |_| |
   | |  ___) |  __/| |  | |___) | |___| |___ ___) | |___|  _  |
   |_| |____/|_|   |_|  |_|____/|_____|_____|____/ \____|_| |_|
                     Terminal Search Engine v1.0
```

---

## Features

- ⚡ Instant Answers (calculations, unit conversions, facts)
- 📖 Wikipedia-style summaries
- 📚 Definitions
- 🔗 Related topic results with URLs and snippets
- 🕓 Search history (`:history`)
- 🎨 Colourful, formatted terminal output
- 📦 Inline mode: `termsearch "your query"` for quick lookups

---

## Requirements

| Dependency | Notes |
|------------|-------|
| `g++`      | C++17 or later |
| `libcurl`  | HTTP client library |

---

## Installation

### Step 1 — Install Dependencies

**Ubuntu / Debian / WSL:**
```bash
sudo apt update
sudo apt install g++ libcurl4-openssl-dev
```

**macOS (Homebrew):**
```bash
brew install curl
xcode-select --install   # for g++
```

**Fedora / RHEL:**
```bash
sudo dnf install gcc-c++ libcurl-devel
```

**Arch Linux:**
```bash
sudo pacman -S gcc curl
```

---

### Step 2 — Build

```bash
make
```

Or manually:
```bash
g++ -std=c++17 -Wall -O2 -o termsearch main.cpp -lcurl
```

---

### Step 3 — Run

**Interactive REPL mode (recommended):**
```bash
./termsearch
```

**Single query mode:**
```bash
./termsearch "what is quantum computing"
./termsearch 100 USD to EUR
./termsearch "define entropy"
```

---

### Step 4 — Install System-Wide (optional)

So you can type `termsearch` from anywhere:
```bash
sudo make install
```

To uninstall:
```bash
sudo make uninstall
```

---

## Usage

Once inside the REPL:

| Command        | Description                |
|----------------|----------------------------|
| `<query>`      | Search for anything        |
| `:help`        | Show help                  |
| `:history`     | Show your search history   |
| `:clear`       | Clear the screen           |
| `:quit`        | Exit                       |

---

## Example Searches

```
TermSearch ❯ what is machine learning
TermSearch ❯ 500 EUR to NGN
TermSearch ❯ define serendipity
TermSearch ❯ who invented the telephone
TermSearch ❯ Python programming language
TermSearch ❯ speed of light
```

---

## Project Structure

```
terminal_search/
├── main.cpp      ← Full source code
├── Makefile      ← Build system
└── README.md     ← This file
```

---

## Notes

- Results come from the **DuckDuckGo Instant Answers API** (free, no key required)
- Best for: facts, definitions, calculations, conversions, named entities
- Requires an active internet connection
- Works on Linux, macOS, and Windows (WSL)
