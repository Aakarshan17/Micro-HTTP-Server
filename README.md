# Custom Micro HTTP/1.1 Server

## Project Overview
This project is a lightweight custom web server built in C using the Berkeley Socket API. It manually handles HTTP/1.1 GET requests, serves static files, and returns proper HTTP responses.

## Features
- TCP socket server
- Manual HTTP request parsing
- Static file serving
- 200 OK, 404 Not Found, 405 Method Not Allowed
- MIME type support for HTML, CSS, JS, PNG, JPG
- Basic path traversal protection

## Technologies Used
- C
- Berkeley Sockets
- HTTP/1.1
- File I/O

## How to Compile
```bash
gcc src/server.c -o server