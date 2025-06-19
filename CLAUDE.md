# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

ns-3 is a discrete-event network simulator for Internet systems, written in C++ with Python bindings. The project uses CMake for building but provides a custom `ns3` wrapper script for easier command-line usage.

## Build System

### Essential Commands

**Configuration:**
```bash
./ns3 configure --enable-examples --enable-tests  # Basic setup
./ns3 configure --help                            # Show all options
```

**Building:**
```bash
./ns3 build                                       # Build entire project
./ns3 build [target]                             # Build specific target
```

**Running:**
```bash
./ns3 run simple-global-routing                  # Run example program
./ns3 run "program [args]"                       # Run with arguments
```

**Testing:**
```bash
./test.py                                        # Run all tests
./test.py -s module-name                         # Run specific module tests
./test.py -v                                     # Verbose output
```

**Utilities:**
```bash
./ns3 clean                                      # Clean build artifacts
./ns3 show targets                               # List available targets
```

## Architecture

### Core Structure
- **`src/`** - 49 official modules (core, network, internet, wifi, lte, etc.)
- **`contrib/`** - Third-party modules
- **`examples/`** - Example programs organized by topic
- **`scratch/`** - User simulation scripts
- **`utils/`** - Development utilities

### Module Organization
Each module follows this structure:
```
src/module-name/
├── CMakeLists.txt      # Build configuration
├── model/              # Core implementation (.cc/.h)
├── helper/             # Helper classes for easier usage
├── test/               # Unit tests
├── examples/           # Usage examples
└── doc/                # Documentation
```

### Key Design Patterns
- **Attribute System**: Configuration through TypeId attributes
- **Callback System**: Event-driven programming with Callback<> templates  
- **Smart Pointers**: Extensive use of Ptr<> for memory management
- **Logging**: Hierarchical logging system with NS_LOG_*
- **Tracing**: Packet and event tracing for analysis

## Development Workflow

### Creating New Modules
```bash
./utils/create-module.py module-name    # Generate module template
```

### Code Style
- **Clang-format**: Microsoft-based style, 100-char limit
- **Pointer alignment**: Left (`int* ptr`)
- **Include order**: ns3/, system, local headers
- **Standard**: C++20

### Testing Requirements
- All code must build with examples and tests enabled
- Tests must pass before commits
- Use `./test.py -s module-name` for module-specific testing

### Commit Guidelines
- Present tense, imperative mood ("Add feature" not "Added feature")
- Reference modules: "core, network: Add new feature"
- 72 character limit for first line
- Use "(fixes #issue)" for bug fixes

## Common Development Tasks

### Running Single Tests
```bash
./test.py -s core                       # Run core module tests
./test.py -e simple-global-routing      # Run specific example
```

### Debugging
```bash
./ns3 run "program --help"              # Show program options
./ns3 run program --command-template "gdb --args %s"  # Run with gdb
```

### Building Specific Modules
```bash
./ns3 build core                        # Build only core module
./ns3 build wifi-simple-adhoc           # Build specific example
```

## Key Files

- **`.ns3rc`** - Build configuration settings
- **`CMakeLists.txt`** - Build system configuration
- **`test.py`** - Main test runner
- **`utils/create-module.py`** - Module generator
- **`.clang-format`** - Code formatting rules

## Module Dependencies

When working with modules, understand the dependency hierarchy:
- **core** - Base classes, logging, attributes
- **network** - Packets, nodes, devices
- **internet** - IP, TCP, UDP protocols
- **applications** - Application layer protocols
- **wifi/lte/etc.** - Technology-specific implementations

## Python Bindings

Python bindings are available but may not cover all C++ APIs. Use:
```python
from ns import ns
help(ns.ClassName)  # Get class documentation
```

## Documentation

- **Manual**: https://www.nsnam.org/docs/manual/html/
- **API Reference**: https://www.nsnam.org/docs/doxygen/
- **Model Library**: https://www.nsnam.org/docs/models/html/