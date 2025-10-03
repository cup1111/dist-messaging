# Contributing Guide

Thank you for your interest in this project! We welcome all forms of contributions.

## How to Contribute

### Report Issues

If you find a bug or have a feature suggestion:

1. Check if there's already a related issue
2. Create a new issue, including:
   - Clear title
   - Detailed description
   - Steps to reproduce (if it's a bug)
   - Expected behavior
   - Actual behavior
   - Environment information (OS, compiler version, etc.)

### Submit Code

1. **Fork this repository**

2. **Create a branch**
   ```bash
   git checkout -b feature/your-feature-name
   # or
   git checkout -b fix/your-bug-fix
   ```

3. **Write code**
   - Follow existing code style
   - Add necessary comments
   - Ensure code compiles
   - Test your changes

4. **Commit changes**
   ```bash
   git add .
   git commit -m "Describe your changes"
   ```
   
   Commit message format:
   - `feat: Add new feature`
   - `fix: Fix bug`
   - `docs: Update documentation`
   - `refactor: Code refactoring`
   - `test: Add tests`
   - `chore: Build/tool related`

5. **Push to your fork**
   ```bash
   git push origin feature/your-feature-name
   ```

6. **Create Pull Request**
   - Clearly describe your changes
   - Reference related issues
   - Wait for code review

## Code Standards

### C++ Code Style

```cpp
// Naming conventions
class MyClass;              // Class name: PascalCase
void myFunction();          // Function name: camelCase
int myVariable;             // Variable name: camelCase
const int MAX_SIZE = 100;   // Constant: UPPER_SNAKE_CASE

// Indentation: 4 spaces
void example() {
    if (condition) {
        // code
    }
}

// Braces: new line for functions and classes, same line for control statements
class Example {
public:
    void method() {
        if (x) {
            // ...
        }
    }
};

// Pointers and references: type name together
int* ptr;
int& ref;

// Prefer smart pointers
std::shared_ptr<Session> session;
std::unique_ptr<Data> data;
```

### Header Guards

```cpp
#pragma once
// or
#ifndef PROJECT_FILE_H
#define PROJECT_FILE_H
// ...
#endif
```

### Comments

```cpp
// Single-line comments for brief explanations

/**
 * Multi-line comments for detailed documentation
 * @param name Parameter description
 * @return Return value description
 */
void function(const std::string& name);
```

## Testing

Before submitting a PR, please ensure:

```bash
# Build project
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Run tests
./build/bin/test_message

# Manual test basic functionality
./build/bin/server &
./build/bin/producer --rate 10 &
./build/bin/client-qt
```

## Documentation

If your changes involve:

- **New features**: Update README.md and related documentation
- **API changes**: Update docs/ARCHITECTURE.md
- **Usage changes**: Update QUICKSTART.md or docs/USAGE_EXAMPLES.md

## Priority Tasks

We welcome contributions in the following areas:

### High Priority
- [ ] Add unit tests (Google Test)
- [ ] Implement auto-reconnect mechanism
- [ ] Add TLS/SSL support
- [ ] Message persistence (SQLite)

### Medium Priority
- [ ] Protocol Buffers support
- [ ] Configuration file loading
- [ ] Logging system (spdlog)
- [ ] Web monitoring interface

### Low Priority
- [ ] Docker image
- [ ] CI/CD (GitHub Actions)
- [ ] Performance benchmark tools
- [ ] More example programs

## Issue Discussion

For major changes, it's recommended to create an issue first to discuss:

1. Describe the feature you want to implement
2. Explain implementation approach
3. Discuss potential impacts
4. Get feedback before starting to code

## Code Review

All PRs will undergo code review. Reviewers will focus on:

- ✅ Code quality and readability
- ✅ Following project standards
- ✅ Adequate testing
- ✅ Documentation updates
- ✅ New dependency introduction
- ✅ Performance impact

## License

By submitting code, you agree to release your contributions under the MIT license.

## Community Guidelines

- Respect others
- Accept constructive criticism
- Focus on what's best for the project
- Be friendly to newcomers

## Get Help

If you need help:

1. Check existing documentation
2. Search closed issues
3. Create a new issue to ask

---

Thank you for your contributions! 🎉
