# Larafrick

<img width="1672" height="941" alt="1b54eb5a-408d-48b7-90f8-670207b459b7" src="https://github.com/user-attachments/assets/2483801d-d31a-45b7-84b8-4048262cc858" />

**Laravel reimagined in idiomatic Brainf\*ck.**

Laravel came to Rust. Laravel came to Go. Every language deserves an elegant web
framework, so here is one for the language with eight commands and no strings.

Larafrick is a real web framework, and it is 100% Brainf\*ck. The HTTP kernel,
the router, the validator, the view compiler, the build and the command line
are all `.bf` files. You write your handlers and middleware in Brainf\*ck. Even
your list of routes is a Brainf\*ck program.

The build turns your app into **one Brainf\*ck program**, `public/index.bf`. Each
HTTP request arrives on that program's stdin as raw bytes. The program parses
the request, matches a route, runs middleware, validates the parameters, runs
your handler, renders a view and prints the whole HTTP response.

```text
$ printf 'GET /add/2/3 HTTP/1.1\r\n\r\n' | ./lbf public/index.bf | grep h1
<h1>2 + 3 = 5</h1>
```

That `5` came from `http/handlers/add.bf`.

> [!NOTE]
> Larafrick is a parody and a tribute. It is not affiliated with, endorsed by or
> sponsored by Laravel or its owners. "Laravel" is a trademark of its respective
> owner. Larafrick uses none of Laravel's code, logos or artwork.

## Contents

- [What is in the box](#what-is-in-the-box)
- [Quick start](#quick-start)
- [Why `| sh`?](#why--sh)
- [Laravel and Larafrick](#laravel-and-larafrick)
- [Handy recipes](#handy-recipes)
- [How it works](#how-it-works)
- [Directory structure](#directory-structure)
- [Routing](#routing)
- [Validation](#validation)
- [Middleware](#middleware)
- [Handlers](#handlers)
- [Views](#views)
- [Errors](#errors)
- [The command line](#the-command-line)
- [Deployment](#deployment)
- [The runtime contract](#the-runtime-contract)
- [Limits](#limits)
- [FAQ](#faq)

## What is in the box

| File                   | Size       | What it is                                                     |
| ---------------------- | ---------- | -------------------------------------------------------------- |
| `larafrick.bf`         | 234 KB     | The command line: `new`, `build`, `serve`, `route:list`, `make:*` |
| `framework/kernel.bf`  | 138 KB     | Reads the HTTP request onto the tape                           |
| `framework/respond.bf` | 146 KB     | Picks the status and prints the status line and the headers    |
| `framework/finish.bf`  | 41 KB      | Prints the built-in error page when no view did                |
| `framework/build.bf`   | 549 KB     | The route compiler                                             |
| `framework/view.bf`    | 52 KB      | The view compiler                                              |
| `framework/check.bf`   | 4 KB       | The handler checker                                            |
| `framework/lbf.c`      | 457 lines  | The Brainf\*ck interpreter: the "PHP binary" of Larafrick      |

Everything in the repo is Brainf\*ck, except `lbf.c`, the HTML templates and
these docs. `lbf.c` is the one exception, because something has to run the
Brainf\*ck, the way PHP runs Laravel. It knows nothing about HTTP, routes or
views. Any Brainf\*ck interpreter that keeps
[the runtime contract](#the-runtime-contract) can run a Larafrick app.

## Quick start

You need a C compiler and a POSIX shell.

```sh
cd larafrick
cc -O2 -o lbf framework/lbf.c
./lbf larafrick.bf serve | sh
```

Open <http://127.0.0.1:8000>. The welcome page has links that show every
feature.

To start your own app:

```sh
./lbf larafrick.bf new blog | sh
cd blog
./lbf larafrick.bf serve | sh
```

`new` copies `lbf` into the new app when you have built it. If not, it tells
you to build it there.

## Why `| sh`?

Brainf\*ck has `,` to read a byte and `.` to print one. It cannot open a file,
make a folder or listen on a socket. So `larafrick.bf` does what any Brainf\*ck
program can do: it reads your command and prints a shell script. `sh` runs it.
Leave out `| sh` to see what a command will do:

```text
$ ./lbf larafrick.bf make:view posts.show
test -f bootstrap/app.bf || { echo "larafrick: run this in a Larafrick app folder" >&2; exit 1; }
test ! -e resources/views/posts/show.html || { echo 'larafrick: this already exists: resources/views/posts/show.html' >&2; exit 1; }
mkdir -p "$(dirname resources/views/posts/show.html)" || exit 1
cat > resources/views/posts/show.html <<'LARAFRICK'
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>posts.show</title>
</head>
<body>
<h1>posts.show</h1>
</body>
</html>
LARAFRICK
echo 'larafrick: made resources/views/posts/show.html'
```

The script has only plain commands: `test`, `mkdir`, `cat`, `cp`, `fold`.
Brainf\*ck made every decision before `sh` saw it. The build works the same way:
`framework/build.bf` prints a script that runs `framework/view.bf` and
`framework/check.bf` and joins their output into `public/index.bf`.

## Laravel and Larafrick

| Laravel                                | Larafrick                                                      |
| -------------------------------------- | -------------------------------------------------------------- |
| `routes/web.php`                       | `routes/web.bf`: a Brainf\*ck program that prints your routes  |
| `bootstrap/app.php`                    | `bootstrap/app.bf`: a Brainf\*ck program that prints your global middleware |
| Route parameters and rules             | `{id:numeric\|max:6}` in the route path                         |
| Controllers                            | Handlers: `http/handlers/*.bf`                                  |
| Middleware                             | Middleware: `http/middleware/*.bf`                              |
| Validation, 422 responses              | Rules on route parameters, with Laravel's messages             |
| Templates                              | Views: HTML pages with `{{ }}` and `{!! !!}` placeholders      |
| `resources/views/errors/404...`        | `resources/views/errors/404.html`                               |
| `public/index.php`                     | `public/index.bf`                                               |
| PHP                                    | `lbf`                                                           |
| The console                            | `./lbf larafrick.bf COMMAND \| sh`                              |
| `laravel new blog`                     | `./lbf larafrick.bf new blog \| sh`                             |
| ORM, sessions, queues, cache           | Nothing. The tape is wiped after every request.                |

## Handy recipes

Writing Brainf\*ck is easy. The language has eight commands. Handlers may not
use `.` or `,`, so you only need six. Here are some handy recipes for everyday
web work. Every one of them runs.

### Define a handler

```sh
./lbf larafrick.bf make:route GET /ping ping | sh
./lbf larafrick.bf make:handler ping | sh
./lbf larafrick.bf make:view ping | sh
```

Open `http/handlers/ping.bf`. It has notes and no code. A handler with no code
is a correct handler: it does nothing, and then the view prints the page.
Congratulations. You have defined a handler.

### Return `201 Created`

In Laravel: `return response()->view('created', [], 201);`

In Larafrick, `http/handlers/created.bf`:

```bf
Answer 201 Created and still show the view

>>>>>>>>>>+<<<<<<<<<<   cell 10 is the last status digit  200 becomes 201
```

The status waits in cells 8 to 10 as three ASCII digits. It starts at `200`.
Add 1 to the last digit. That is shorter than the PHP.

### Add a response header

In Laravel: `$response->header('Cache-Control', 'no-store');`

In Larafrick, the middleware `http/middleware/no-store.bf`:

```bf
Send the header Cache Control with the value no store

>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>[>]   go to the end of the header buffer
>++++++[<+++++++++++>-]<+>         C
>++++++++[<++++++++++++>-]<+>      a
>+++++++++[<+++++++++++>-]         c
>++++++++[<+++++++++++++>-]        h
>++++++++++[<++++++++++>-]<+>      e
>+++++[<+++++++++>-]               dash
>++++++[<+++++++++++>-]<+>         C
>++++++++++[<+++++++++++>-]<+>     o
>++++++++++[<+++++++++++>-]        n
>+++++++++[<+++++++++++++>-]<->    t
>++++++++[<++++++++++++++>-]<++>   r
>++++++++++[<+++++++++++>-]<+>     o
>+++++++++[<++++++++++++>-]        l
>+++++++[<++++++++>-]<++>          colon
>++++[<++++++++>-]                 space
>++++++++++[<+++++++++++>-]        n
>++++++++++[<+++++++++++>-]<+>     o
>+++++[<+++++++++>-]               dash
>+++++++++[<+++++++++++++>-]<-->   s
>+++++++++[<+++++++++++++>-]<->    t
>++++++++++[<+++++++++++>-]<+>     o
>++++++++[<++++++++++++++>-]<++>   r
>++++++++++[<++++++++++>-]<+>      e
+++++++++++++>                     CR
++++++++++>                        LF
<[<]<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<   back home
```

The header buffer starts at cell 47. `[>]` walks past the headers that are
already there. After that, each byte is a small multiplication. The first line
says "Cache Control" with no dash, because a dash in a note is code.

Name the middleware after a route: `GET /fresh fresh no-store`.

### Pass a value to a view

In Laravel: `return view('answer', ['answer' => 42]);`

In Larafrick, `http/handlers/answer.bf`:

```bf
Give the view a value: answer is 42

>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>   go to cell 6352: the name of data slot 12
>++++++++[<++++++++++++>-]<+>>>>      a
>++++++++++[<+++++++++++>-]>>>        n
>+++++++++[<+++++++++++++>-]<-->>>>   s
>++++++++++[<++++++++++++>-]<->>>>    w
>++++++++++[<++++++++++>-]<+>>>>      e
>++++++++[<++++++++++++++>-]<++       r
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>   go to cell 6448: the value
>++++[<+++++++++++++>-]>>>            4
>+++++[<++++++++++>-]<                2
<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<   back home
```

Data slot 12 is only 6,352 cells from home, so the first line is 6,352 `>`
long. Scroll right. The last line brings you home, so scroll back. The view
prints the value with `{{ answer }}`.

### Maintenance mode

Laravel has a command for maintenance mode. Larafrick has a middleware,
`http/middleware/down.bf`:

```bf
Maintenance mode  Every request gets 503 Service Unavailable

>>>>>>>>+++   cell 8: 2 becomes 5
>>+++         cell 10: 0 becomes 3
>+            cell 11: HALT
<<<<<<<<<<<   home
```

Add 3 to the `2` and 3 to the last `0`, and `200` becomes `503`. Arithmetic.
This counts on the status being `200`, so no global middleware before it may
change the status.

To turn it on for every request, `bootstrap/app.bf` must also print
`middleware down`. Append this to it:

```bf
Also print: middleware down

++++++++++[>++++++++++>+++<<-]   cells 1 and 2 get 100 and 30
>+++++++++.                      m
----.                            i
-----.                           d
.                                d
++++++++.                        l
-------.                         e
++++++++++++++++++.              w
----------------------.          a
+++++++++++++++++.               r
-------------.                   e
>++.                             space
<-.                              d
+++++++++++.                     o
++++++++.                        w
---------.                       n
>----------------------.         newline (10)
[-]<[-]<                         clear cells 2 and 1 and go home
```

To end maintenance, delete what you appended.

### Next steps

For an `if`, read `http/handlers/users/show.bf`. It is only 72 KB.
`http/handlers/add.bf` adds two digits in 87 KB. To compare two strings, see
the `auth` middleware, which leaves it as an exercise for the reader.

## How it works

### The build

```text
bootstrap/app.bf ──> lbf ──┐  middleware frame-guard
routes/web.bf ─────> lbf ──┤  GET /users/{id:numeric} users.show
                           v
                 framework/build.bf ──> storage/framework/build.sh
                                           │
                     framework/check.bf <──┤  each handler and middleware
                     framework/view.bf  <──┤  each view
                                           v
                                     public/index.bf
```

1. `lbf` runs `bootstrap/app.bf` and `routes/web.bf`. They print lines like
   `middleware frame-guard` and `GET /users/{id:numeric} users.show`.
2. `framework/build.bf` reads these lines and checks them. It compiles each
   route into Brainf\*ck that checks the method, matches the path and checks
   the rules. It prints a shell script, `storage/framework/build.sh`.
3. The script runs `framework/check.bf` on each handler and middleware. It runs
   `framework/view.bf` on each view. `view.bf` turns a template into a script
   that prints the Brainf\*ck for that view.
4. The script joins `kernel.bf`, the global middleware, the routes,
   `respond.bf`, the views, the error views and `finish.bf` into
   `public/index.bf`.

The build of the example app takes about one second.

### A request

`lbf` starts `public/index.bf` once for each request. The program does these
steps:

1. **The kernel** reads the method, the path and the headers. It splits the
   path into segments and decodes `%XX` escapes. It skips the query string. It
   keeps three headers: `Host`, `User-Agent` and `Authorization`.
2. **Global middleware** runs.
3. **The routes** are tried in order. For each route: check the method, match
   the segments, run the route middleware, check the rules, run the handler.
   The first route that matches wins.
4. **The response** starts. No match gives 404, or 405 when a route has the
   path but not the method. The program prints the status line and the headers.
5. **The view** of the route prints the body, or the error view prints it.
   Without an error view, the built-in error page prints it. A `HEAD` request
   gets no body.

Any middleware or handler can stop the request: it sets a status and the
HALT cell. See [Handlers](#handlers).

## Directory structure

```text
larafrick.bf               the command line
bootstrap/app.bf          prints the global middleware
routes/web.bf             prints the routes
http/handlers/            handlers (.bf)
http/middleware/          middleware (.bf)
resources/views/          views (.html)
resources/views/errors/   error pages, like 404.html
framework/                Larafrick itself: the kernel, the compilers and lbf.c
storage/framework/        build files (the build makes them)
public/index.bf           the app as one Brainf*ck program (the build makes it)
```

## Routing

`routes/web.bf` is a Brainf\*ck program. Its output is your list of routes, one
route on each line:

```text
METHOD   /path                    name           [middleware ...]

GET      /                        welcome
GET      /users/{id:numeric}      users.show
POST     /posts                   posts.store    auth
GET|POST /search                  search
ANY      /ping                    ping
```

Each route is Brainf\*ck that prints its line. You can write a route by hand.
This route prints `GET /ping ping`:

```bf
GET /ping ping

++++++++[>++++>+++++++++>++++++++++++++<<<-]   cells 1 2 3 get 32 72 112
>>-.                                           G
--.                                            E
+++++++++++++++.                               T
<.                                             space
+++++++++++++++.                               slash
>>.                                            p
-------.                                       i
+++++.                                         n
-------.                                       g
<<---------------.                             space
>>+++++++++.                                   p
-------.                                       i
+++++.                                         n
-------.                                       g
<<----------------------.                      newline (10)
[-]>[-]>[-]<<<                                 clear cells 1 2 3 and go home
```

End each route with a newline. Then put every cell back to zero and the
pointer on cell 0. The next route starts on that clean tape.

Or let `make:route` append the plainest Brainf\*ck that prints one more line:
runs of `+` and `-`, a `.` for each byte, and a `[-]` at the end.

```sh
./lbf larafrick.bf make:route GET /posts/{id:numeric} posts.show | sh
./lbf larafrick.bf make:route 'GET|POST /search search' | sh    # quote a line with a |
./lbf larafrick.bf route:list | sh
```

- **Methods:** `GET`, `HEAD`, `POST`, `PUT`, `PATCH`, `DELETE` or `OPTIONS`.
  Join several with `|`, or write `ANY`. A `GET` route also answers `HEAD`.
- **The path** starts with `/` and has at most 8 segments. A fixed segment has
  1 to 63 printable ASCII bytes, but not `/ { } % ? #`.
- **Parameters:** `{name}` matches one segment that is not empty. The name has
  1 to 20 letters, digits or `_`. Add rules after a colon:
  `{name:alpha|max:20}`. See [Validation](#validation). These names are
  reserved: `field`, `message`, `reason`, `method`, `status`, `location`.
- **The name** finds the files. The route `users.show` uses the handler
  `http/handlers/users/show.bf` and the view `resources/views/users/show.html`.
  A route needs at least one of the two. A name has letters, digits, `_`, `-`
  and dots.
- **Middleware** names after the route name run for that route only.
- **Order:** the first matching route wins. Put `/users/me` above
  `/users/{id}`.
- A line that starts with `#` is a comment. A line has at most 255 bytes. An
  app has at most 200 routes.

Paths are matched after `%XX` decoding. A trailing slash is ignored, so
`/users/42/` is `/users/42`. The query string (`?page=2`) is skipped.

The build stops with a clear message when a line is wrong:

```text
larafrick: unknown validation rule in: GET /bad/{x:wat} bad
```

## Validation

Rules go on route parameters. They run after the route middleware and before
the handler.

```text
GET  /hello/{name:alpha|max:20}                   hello
GET  /add/{a:numeric|size:1}/{b:numeric|size:1}   add
GET  /brew/{drink:in:tea,coffee}                  brew
```

| Rule         | Passes when the value...                 | Message when it fails                                   |
| ------------ | ---------------------------------------- | ------------------------------------------------------- |
| `numeric`    | has only the digits 0 to 9               | The id field must be a number.                          |
| `alpha`      | has only the letters A to Z and a to z   | The name field must only contain letters.               |
| `alpha_num`  | has only letters and digits              | The v field must only contain letters and numbers.      |
| `alpha_dash` | has only letters, digits, `-` and `_`    | The v field must only contain letters, numbers, dashes, and underscores. |
| `lowercase`  | has no capital letters                   | The v field must be lowercase.                          |
| `uppercase`  | has no small letters                     | The v field must be uppercase.                          |
| `min:N`      | has N bytes or more                      | The v field must be at least N characters.              |
| `max:N`      | has N bytes or fewer                     | The name field must not be greater than N characters.   |
| `size:N`     | has exactly N bytes                      | The a field must be N characters.                       |
| `in:a,b,c`   | is one of the listed words               | The selected drink is invalid.                          |

`N` is a number from 0 to 99. In a message, `_` in the parameter name becomes a
space, as in Laravel: `{first_name:alpha}` fails with "The first name field
must only contain letters."

The first failing rule wins. The answer is `422 Unprocessable Content`. The
error page can show `{{ message }}` and `{{ field }}`.

## Middleware

Middleware is a Brainf\*ck file in `http/middleware/`. It runs before the
handler. It uses the same tape as a handler (see the next section), and it can
stop the request. This one stops every request with 403:

```bf
Stop the request with 403 Forbidden

>>>>>>>>                                                go to cell 8: the first status digit
[-]++++++++++++++++++++++++++++++++++++++++++++++++++++ 4 (ASCII 52)
>[-]++++++++++++++++++++++++++++++++++++++++++++++++    0 (ASCII 48)
>[-]+++++++++++++++++++++++++++++++++++++++++++++++++++ 3 (ASCII 51)
>+                                                      cell 11: HALT
<<<<<<<<<<<                                             back home to cell 0
```

- **Global middleware** runs on every request, before routing. List it in
  `bootstrap/app.bf`: that program prints lines like `middleware frame-guard`.
  One line can name several.
- **Route middleware** follows the route name in a route line.
- Global middleware runs first, then route middleware, in the order you list
  them. After one of them sets HALT, nothing else runs.

The example app has two:

- `frame-guard` (global) adds `X-Frame-Options: SAMEORIGIN` to every response.
  It walks to the end of the header buffer with `[>]` and writes the header
  line one byte per cell.
- `auth` answers 401 when the request has no `Authorization` header. A real
  app would check the token. Comparing strings in Brainf\*ck is left as an
  exercise for the reader.

`./lbf larafrick.bf make:middleware NAME | sh` makes a middleware with notes and
no code. The Brainf\*ck is yours to write.

## Handlers

A handler is the code of a route. It is plain Brainf\*ck. It runs when its route
matches and the rules pass. It talks to the framework through the tape.

`./lbf larafrick.bf make:handler users.show | sh` makes
`http/handlers/users/show.bf` with notes and no code. The Brainf\*ck is yours to
write.

### The rules

- The pointer starts on cell 0 ("home"). It must end there.
- **Handlers do not print.** Only the kernel may use `.` and `,`. The build
  runs `framework/check.bf` on every handler and middleware. It rejects `.`,
  `,` and brackets that do not match.
- Cells 14 to 45 are scratch cells for you. Leave them at zero.
- Every other character is a comment. So a comment must not contain
  `+ - < > [ ] . ,`. The `-` in "user-agent" is code!

### The tape

| Cells          | What is there                                                       |
| -------------- | ------------------------------------------------------------------- |
| 0              | home. Zero.                                                         |
| 8, 9, 10       | the status as three ASCII digits. `200` at the start.               |
| 11             | HALT. Add 1 to stop the request with the status in cells 8 to 10.   |
| 14 to 45       | scratch cells for handlers                                          |
| 47 to 302      | the header buffer: extra response header lines, `Name: value\r\n`, then a zero |
| 488 + 488 × s  | slot `s`                                                            |

A **slot** is a named string. In slot `s` with base `B = 488 + 488 × s`:

- name byte `j` is at `B + 8 + 4j` (at most 23 bytes),
- value byte `j` is at `B + 104 + 4j` (at most 95 bytes),
- a zero ends the name and the value,
- the three cells after each byte are spare cells. Leave them at zero.

| Slot     | Name                    | Value byte 0 at          | What it is                              |
| -------- | ----------------------- | ------------------------ | --------------------------------------- |
| 3 to 10  | the parameter name      | 2056 + 488 × (k − 1)     | path segment `k` (1 to 8)               |
| 11       | `method`                | 5960                     | the request method                      |
| 12 to 15 | you choose              | 6448, 6936, 7424, 7912   | data slots: values for the view         |
| 16       | `header.host`           | 8400                     | the `Host` header                       |
| 17       | `header.user-agent`     | 8888                     | the `User-Agent` header                 |
| 18       | `header.authorization`  | 9376                     | the `Authorization` header              |
| 20       | `location`              | 10352                    | the redirect target                     |
| 21       | `content-type`          | 10840                    | replaces `text/html; charset=UTF-8`     |

To give a value to the view, write a name and a value into a data slot. For
example, `http/handlers/add.bf` adds two digits. It writes the name `sum` at
cells 6352, 6356 and 6360 and the digits of the sum at 6448 and up. The view
prints it with `{{ sum }}`.

Views have no `@if`, so a handler picks the words. `http/handlers/users/show.bf`
writes `an administrator` or `a regular user` into a slot named `role`.

To **redirect**, write `302` into cells 8 to 10, add 1 to HALT and write the
target into slot 20. `http/handlers/home.bf` does that.

To **abort**, write any status and add 1 to HALT. `http/handlers/brew.bf`
answers `418 I'm a teapot` when you ask for coffee.

To **change the status** and still show the route's view, write the status
and leave HALT at zero. `201` is a good example.

The handlers of the example app have notes. Read them: they are mostly `>` and
`<`, because slot 12 is 6,448 cells from home.

## Views

Views live in `resources/views/` and end in `.html`. A view is one whole HTML
page. The build compiles each one into Brainf\*ck with `framework/view.bf`.

```html
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>User {{ id }}</title>
</head>
<body>
<h1>User #{{ id }}</h1>
<p>This user is {{ role }}.</p>
{{-- the users.show handler wrote role --}}
</body>
</html>
```

| Syntax           | What it does                                              |
| ---------------- | --------------------------------------------------------- |
| `{{ name }}`     | Print a value, HTML-escaped: `& < > " '` become entities. |
| `{!! name !!}`   | Print a value as it is.                                   |
| `{{-- note --}}` | A comment. It prints nothing.                             |

Every other byte prints as it is, including `@` and a single `{`. A value name
has 1 to 23 letters, digits, `_`, `-` and dots.

Views have no layouts, no includes and no `@if`. When a page must change, a
handler writes the words into a data slot, and the view prints them. See
[Handlers](#handlers).

### Values

| Value                   | What it prints                                                  |
| ----------------------- | --------------------------------------------------------------- |
| route parameters        | the decoded path segment, like `World`                          |
| data slot names         | what a handler wrote, like `{{ sum }}`                          |
| `method`                | the request method                                              |
| `header.host`, `header.user-agent`, `header.authorization` | a request header (at most 95 bytes) |
| `status`                | the status code, like `200` or `404`                            |
| `reason`                | the reason phrase, like `OK` or `Not Found`                     |
| `message`               | the validation message, or else the reason phrase               |
| `field`                 | the parameter that failed validation                            |
| `location`              | the redirect target                                             |

A value that no slot has prints nothing.

## Errors

| Status | When                                                                     |
| ------ | ------------------------------------------------------------------------ |
| 400    | The request line or the headers are broken. Examples: a method in small letters, a header line without a colon, or a `%XX` escape that is bad or decodes to a control byte. |
| 404    | No route has this path.                                                  |
| 405    | A route has this path, but not this method.                              |
| 414    | A path segment has more than 63 bytes, the path has more than 8 segments, or the query string is over 32 KB. |
| 422    | A validation rule failed.                                                |
| 431    | The headers are over 32 KB.                                              |
| any    | A middleware or a handler set a status and HALT.                         |

For an error, Larafrick renders `resources/views/errors/<status>.html` when it
exists, and its built-in error page when it does not. Error views work for
400, 401, 403, 404, 405, 408, 410, 413, 414, 418, 419, 422, 429, 431, 500 and
503. An error view is a whole page too. It can print `{{ status }}`,
`{{ reason }}` and `{{ message }}`.

## The command line

Run each command as `./lbf larafrick.bf COMMAND | sh`.

| Command                | What it does                                                    |
| ---------------------- | --------------------------------------------------------------- |
| `new NAME`             | Make a new app in the folder `NAME`.                            |
| `build`                | Compile the app into `public/index.bf`.                         |
| `serve [ADDRESS]`      | Build, then serve on `ADDRESS` (default `127.0.0.1:8000`).      |
| `route:list`           | Show the global middleware and the routes.                      |
| `make:route LINE`      | Add a route line to `routes/web.bf`.                            |
| `make:handler NAME`    | Make `http/handlers/NAME.bf`. Dots make folders.                |
| `make:middleware NAME` | Make `http/middleware/NAME.bf`.                                 |
| `make:view NAME`       | Make `resources/views/NAME.html`. Dots make folders.            |
| `help`                 | Show the commands.                                              |

The scripts use `./lbf` by default. Set `LBF` for `sh` to use another one:
`lbf larafrick.bf build | LBF=lbf sh`.

`serve` reads `public/index.bf` again for each request, so a new build takes
effect at once. Run `./lbf larafrick.bf build | sh` in another terminal after a
change.

## Deployment

`public/index.bf` reads a request on stdin and writes the response on stdout.
So any server that starts one process per connection can serve it. That is how
CGI worked in 1993. With [socat](http://www.dest-unreach.org/socat/):

```sh
socat -T 10 TCP-LISTEN:8000,reuseaddr,fork EXEC:"/srv/app/lbf /srv/app/public/index.bf"
```

`-T 10` closes connections that stay idle for 10 seconds. Put a reverse proxy
(Caddy, nginx) in front for TLS. Each request gets a new process and a clean
tape, so requests cannot leak data into each other.

## The runtime contract

Every `.bf` file in Larafrick is portable Brainf\*ck. An interpreter must keep
these rules:

- Cells hold 8 bits and wrap: 255 + 1 = 0 and 0 - 1 = 255.
- The tape has at least 11,300 cells. `lbf` has 65,536.
- The pointer starts on cell 0. The programs never move left of cell 0.
- At end of input, `,` stores 0.
- Output is raw bytes.

`lbf` folds runs of `+ - < >` into one step, `[-]` into a clear, and "move
loops" like `[->>+<<]` into multiply steps. That is why long pointer moves are
cheap. `./lbf -s public/index.bf` prints the number of steps on stderr.

For the example app, `public/index.bf` is about 1.2 MB. A request without
headers takes about 36,000 `lbf` steps. A request with typical browser headers
takes about 390,000 steps, because the kernel reads every header byte. Either
way, a request takes about 10 ms, and most of that time goes to loading the
program.

## Limits

Larafrick is a real framework with honest limits:

- **No request bodies, query strings or cookies.** Larafrick reads the method,
  the path and three headers.
- **No state.** No database, no sessions, no cache. Each request starts on a
  zero tape.
- **Small numbers.** A cell holds 0 to 255.
- **Fixed sizes.** 8 path segments of 63 bytes. Header values are cut to 95
  bytes. 4 data slots.
- **Plain views.** A view is one whole page, with no layouts, includes or `@if`.
- **One request per connection.** Every response has `Connection: close`.

## FAQ

**Is this a joke?**
The name is. The framework is not. It routes, validates, runs middleware,
escapes your output and returns correct status codes.

**Did someone write a megabyte of Brainf\*ck by hand?**
No. A compiler wrote the framework's Brainf\*ck once, and then the compiler was
thrown away. What is left is the Brainf\*ck. It is not meant to be read. It is
Brainf\*ck.

**Where is the ORM?**
There is no database. A tape that is wiped after every request is a cache with
a perfect invalidation strategy.

**Can I use my own interpreter?**
Yes. See [the runtime contract](#the-runtime-contract). Without `lbf -S`, you
need a server like socat to give it requests.

**Does it scale?**
It forks a process per request. So did the web in 1995.

**Why "frick"?**
It is a family framework.

## License

Larafrick is open-source software under the [MIT license](LICENSE.md).
