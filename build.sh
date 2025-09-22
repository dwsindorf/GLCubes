#!/bin/bash

# Simple Make Wrapper Script
# Since your Makefile works, this just provides a nicer interface

PROJECT_NAME="MarchingCubesGL"

# Colors
if [[ -t 1 ]]; then
    GREEN='\033[0;32m'
    BLUE='\033[0;34m'
    RED='\033[0;31m'
    YELLOW='\033[1;33m'
    NC='\033[0m'
else
    GREEN=''
    BLUE=''
    RED=''
    YELLOW=''
    NC=''
fi

print_status() { echo -e "${BLUE}[INFO]${NC} $1"; }
print_success() { echo -e "${GREEN}[SUCCESS]${NC} $1"; }
print_error() { echo -e "${RED}[ERROR]${NC} $1"; }
print_warning() { echo -e "${YELLOW}[WARNING]${NC} $1"; }

# Check if Makefile exists
check_makefile() {
    if [[ ! -f "Makefile" ]]; then
        print_error "Makefile not found in current directory"
        return 1
    fi
    return 0
}

# Build using make
build_with_make() {
    print_status "Building with make..."
    
    if make; then
        print_success "Build completed successfully"
        
        # Find the executable
        if [[ -f "$PROJECT_NAME" ]]; then
            local size=$(ls -lh "$PROJECT_NAME" | awk '{print $5}')
            print_status "Executable: $PROJECT_NAME (size: $size)"
        elif [[ -f "$PROJECT_NAME.exe" ]]; then
            local size=$(ls -lh "$PROJECT_NAME.exe" | awk '{print $5}')
            print_status "Executable: $PROJECT_NAME.exe (size: $size)"
        else
            print_warning "Build completed but executable not found"
        fi
        return 0
    else
        print_error "Build failed"
        return 1
    fi
}

# Clean using make
clean_with_make() {
    print_status "Cleaning with make..."
    if make clean; then
        print_success "Clean completed"
    else
        print_error "Clean failed"
    fi
}

# Run the application
run_application() {
    local exe=""
    
    if [[ -f "$PROJECT_NAME.exe" ]]; then
        exe="$PROJECT_NAME.exe"
    elif [[ -f "$PROJECT_NAME" ]]; then
        exe="$PROJECT_NAME"
    else
        print_error "Executable not found. Build first with: $0 build"
        return 1
    fi
    
    print_status "Running $exe..."
    "./$exe"
}

# Show environment info
show_environment() {
    print_status "Build Environment:"
    echo "  Working Directory: $(pwd)"
    echo "  Make: $(make --version 2>/dev/null | head -1 || echo 'Not found')"
    echo "  GCC: $(gcc --version 2>/dev/null | head -1 || echo 'Not found')"
    echo "  G++: $(g++ --version 2>/dev/null | head -1 || echo 'Not found')"
    
    if command -v wx-config >/dev/null 2>&1; then
        echo "  wxWidgets: $(wx-config --version 2>/dev/null || echo 'wx-config error')"
    else
        echo "  wxWidgets: wx-config not found"
    fi
    
    echo
    if make showenv 2>/dev/null; then
        echo
    else
        print_warning "Makefile doesn't support 'showenv' target"
    fi
}

# Show help
show_help() {
    echo "Make Wrapper Script for MarchingCubes OpenGL"
    echo "============================================"
    echo
    echo "This script provides a simple interface to the working Makefile."
    echo
    echo "Usage: $0 [COMMAND]"
    echo
    echo "Commands:"
    echo "  build  - Build the project using make"
    echo "  clean  - Clean build artifacts using make"
    echo "  run    - Run the built application"
    echo "  test   - Build and run the application"
    echo "  env    - Show build environment"
    echo "  help   - Show this help"
    echo
    echo "Direct make commands you can also use:"
    echo "  make         - Build the project"
    echo "  make clean   - Clean build artifacts"
    echo "  make test    - Run the application"
    echo "  make showenv - Show make environment"
}

# Main function
main() {
    if ! check_makefile; then
        exit 1
    fi
    
    case "${1:-build}" in
        "build")
            build_with_make
            ;;
        "clean")
            clean_with_make
            ;;
        "run")
            run_application
            ;;
        "test")
            if build_with_make; then
                echo
                run_application
            fi
            ;;
        "env"|"environment")
            show_environment
            ;;
        "help"|"-h"|"--help")
            show_help
            ;;
        *)
            print_error "Unknown command: $1"
            echo
            show_help
            exit 1
            ;;
    esac
}

main "$@"