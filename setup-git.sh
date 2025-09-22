#!/bin/bash

# Git Repository Setup Script for MarchingCubes OpenGL Project

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m'

print_status() { echo -e "${BLUE}[INFO]${NC} $1"; }
print_success() { echo -e "${GREEN}[SUCCESS]${NC} $1"; }
print_warning() { echo -e "${YELLOW}[WARNING]${NC} $1"; }

echo "Setting up Git repository for MarchingCubes OpenGL Project"
echo "========================================================="
echo

# Check if git is available
if ! command -v git >/dev/null 2>&1; then
    echo "Error: Git is not installed or not in PATH"
    exit 1
fi

# Check if already a git repository
if [ -d ".git" ]; then
    print_warning "This directory is already a Git repository"
    echo -n "Reinitialize? (y/N): "
    read -r response
    if [[ ! "$response" =~ ^[Yy]$ ]]; then
        echo "Exiting without changes"
        exit 0
    fi
    rm -rf .git
fi

# Initialize repository
print_status "Initializing Git repository..."
git init

# Create directory structure
print_status "Creating project directory structure..."
mkdir -p src docs build

# Move source files to src directory
if [ -f "MarchingCubesApp.h" ]; then
    print_status "Moving source files to src/ directory..."
    mv MarchingCubesApp.h src/
    mv MarchingCubesApp.cpp src/
    
    # Update Makefile to point to src directory
    if [ -f "Makefile" ]; then
        print_status "Updating Makefile for new directory structure..."
        sed -i 's/CFILES.*=.*/CFILES = src\/MarchingCubesApp.cpp/' Makefile
        sed -i 's/MarchingCubesApp\.o: MarchingCubesApp\.cpp MarchingCubesApp\.h/src\/MarchingCubesApp.o: src\/MarchingCubesApp.cpp src\/MarchingCubesApp.h/' Makefile
        sed -i 's/$(OBJS):.*%.o.*%.cpp/$(OBJS): src\/%.o: src\/%.cpp/' Makefile
        sed -i 's/-I\.\//&-Isrc\//' Makefile
    fi
fi

# Set up git configuration (if not already set globally)
print_status "Checking Git configuration..."
if ! git config user.name >/dev/null 2>&1; then
    echo -n "Enter your name for Git commits: "
    read -r git_name
    git config user.name "$git_name"
fi

if ! git config user.email >/dev/null 2>&1; then
    echo -n "Enter your email for Git commits: "
    read -r git_email
    git config user.email "$git_email"
fi

# Add files to repository
print_status "Adding files to repository..."
git add .gitignore
git add README.md
git add Makefile
git add *.sh

# Add source files
if [ -d "src" ]; then
    git add src/
fi

# Add any additional project files
if [ -f "resource.rc" ]; then
    git add resource.rc
fi

# Create initial commit
print_status "Creating initial commit..."
git commit -m "Initial commit: MarchingCubes OpenGL project foundation

- wxWidgets + OpenGL rendering framework
- Interactive 3D cube visualization
- Mouse controls for rotation and zoom
- Wireframe/lighting toggle options
- Cross-platform build system (Makefile + scripts)
- Ready for MarchingCubes algorithm integration"

# Show repository status
print_success "Git repository initialized successfully!"
echo
print_status "Repository status:"
git status --short
echo
git log --oneline

echo
print_status "Next steps:"
echo "1. Add remote repository:"
echo "   git remote add origin <repository-url>"
echo "2. Push to remote:"
echo "   git push -u origin main"
echo "3. Create development branch:"
echo "   git checkout -b develop"
echo
print_success "Repository setup complete!"

# Optional: Create common branches
echo -n "Create development branch? (y/N): "
read -r create_dev
if [[ "$create_dev" =~ ^[Yy]$ ]]; then
    git checkout -b develop
    print_success "Created and switched to 'develop' branch"
fi