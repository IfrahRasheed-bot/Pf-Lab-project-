# 📚 Smart Library Management System
### Programming Fundamentals – Semester Project

## 1. Introduction

The **Smart Library Management System** is a C++ desktop application developed as a Programming Fundamentals semester project.

The project aims to provide a digital way to organize library book records through a graphical user interface (GUI). It uses C++ for the application logic, OpenGL and FreeGLUT for graphics, and a text file (`books.txt`) to store book records.

## 2. Project Objectives

- Develop a computerized library management application.
- Provide a graphical interface for interacting with the system.
- Organize book information and categories.
- Maintain book availability and borrowing records.
- Read and store book information using file handling.
- Apply fundamental C++ programming concepts in a practical project.
- Organize the application into separate source and header files.

## 3. Technologies and Tools

| Technology / Tool | Purpose |
|---|---|
| C++ | Main programming language |
| OpenGL | Graphics rendering |
| FreeGLUT | Window creation and GUI support |
| Visual Studio Code | Code editing |
| Ubuntu / WSL | Development environment |
| G++ | C++ compiler |
| Text-file handling | Storing book records |
| Git and GitHub | Version control and collaboration |

## 4. Project Structure

The project is divided into separate files to keep the code organized and easier to maintain.

```text
Smart-Library-Management-System/
│
├── main.cpp
├── library.cpp
├── library.h
├── gui.cpp
├── gui.h
├── books.txt
└── README.md
```

### File Descriptions

- **main.cpp** — Main entry point of the application. It starts the program and connects the application flow with the other modules.
- **library.cpp** — Contains the implementation of library-related functionality.
- **library.h** — Provides declarations shared with other parts of the library module.
- **gui.cpp** — Contains the graphical interface implementation using OpenGL and FreeGLUT.
- **gui.h** — Provides declarations shared by the GUI-related code.
- **books.txt** — Stores book records in a pipe-separated text format.
- **README.md** — Documents the project, its structure, and setup instructions.

*Note: The descriptions above explain the intended roles of the files. The exact features available in each file depend on the current source code.*

## 5. Graphical User Interface

The application uses OpenGL and FreeGLUT to create its graphical environment. The GUI code is kept separate from the main application and library-related code to make the project more modular.

The interface is intended to let users interact with library information visually rather than relying only on terminal input.

## 6. Book Database

The project includes a text file named `books.txt` that contains the initial book records.

Each record uses this format:

```text
BookID|Title|Author|Category|Status|Borrower|BorrowDate
```

### Example

```text
B101|The C Programming Language|Brian Kernighan|Programming|0||
B102|Clean Code|Robert C. Martin|Programming|1|Ali Khan|2026-12-15
B103|Starting Out with C++|Tony Gaddis|Programming|0||
```

### Field Description

| Field | Description |
|---|---|
| Book ID | Unique identifier for a book |
| Title | Book title |
| Author | Author's name |
| Category | Book category |
| Status | `0` means available; `1` means borrowed |
| Borrower | Name of the borrower, if borrowed |
| Borrow Date | Date of borrowing, if borrowed |

The supplied `books.txt` contains **18 book records** across these categories:

- Programming
- Science
- Math
- History
- Literature

It currently records **15 available books** and **3 borrowed books**.

## 7. C++ Concepts and Techniques

The project provides practical experience with the following programming concepts, where implemented in the source code:

- **Procedural programming:** Organizing program logic into functions.
- **Functions:** Dividing tasks into smaller, reusable sections.
- **Header files:** Sharing declarations between source files.
- **Modular programming:** Separating the main application, library logic, and GUI.
- **File handling:** Working with the text-based book record file.
- **Variables and data types:** Representing and processing application data.
- **Conditional statements and loops:** Supporting decisions and repeated processing.
- **Graphics programming:** Creating a graphical window and drawing interface elements with OpenGL/FreeGLUT.

## 8. Development Environment

The project was worked on using Visual Studio Code and Ubuntu through Windows Subsystem for Linux (WSL). The G++ compiler was used to build the C++ application.

### Required Packages

On Ubuntu, the graphics development packages can be installed with:

```bash
sudo apt update
sudo apt install g++ freeglut3-dev libglu1-mesa-dev libgl1-mesa-dev
```

## 9. Compilation and Execution

Open the Ubuntu terminal and move to the directory containing the project files.

Compile the source files together:

```bash
g++ -Wall -Wextra -std=c++17 main.cpp library.cpp gui.cpp -o SmartLibrary -lglut -lGLU -lGL
```

Run the application:

```bash
./SmartLibrary
```

Keep `books.txt` in the working directory if the program opens it using a relative file path. The exact compile command may need adjustment if the project uses additional source files or libraries.

## 10. Development Process

The project work can be understood in the following stages:

1. **Planning:** Selecting a library management application as the semester project.
2. **File organization:** Separating the main program, library functionality, and GUI into different files.
3. **Book data preparation:** Creating `books.txt` with book IDs, titles, authors, categories, availability, borrower names, and dates.
4. **GUI development:** Using OpenGL and FreeGLUT for the graphical environment.
5. **Module integration:** Building the application from its separate C++ source files.
6. **Compilation and testing:** Using G++ in Ubuntu/WSL to compile and run the program.
7. **Version control:** Using Git and GitHub to manage project files and collaborate.

## 11. Git and GitHub Collaboration

Git and GitHub are used to keep the project files under version control and coordinate team contributions.

The repository acts as the shared location for the project. Branches can be used to keep individual work separate before changes are combined into the main branch.

This workflow helps track code changes and provides a history of project development.

## 12. Learning Outcomes

Working on this project provides experience in:

- Developing a C++ application using procedural programming.
- Splitting a program across source and header files.
- Understanding how separate modules are connected.
- Working with text files to store records.
- Using OpenGL and FreeGLUT for a graphical application.
- Compiling C++ programs with G++.
- Working in Ubuntu through WSL.
- Using Git and GitHub for version control and teamwork.

## 13. Conclusion

The Smart Library Management System is a practical application of programming fundamentals. It brings together C++, modular source files, a text-based book record file, and an OpenGL/FreeGLUT graphical environment.

The project provides an opportunity to practise organizing a multi-file C++ application, working with stored data, compiling and testing software, and collaborating through Git and GitHub.

---

## Project Information

- **Project:** Smart Library Management System
- **Course:** Programming Fundamentals
- **Programming Language:** C++
- **Graphics:** OpenGL / FreeGLUT
- **Data Storage:** `books.txt`
- **Editor:** Visual Studio Code
- **Compiler:** G++
- **Development Environment:** Ubuntu / WSL
- **Version Control:** Git / GitHub
