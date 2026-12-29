# QuizApp

## Third-party code

- Third-party libraries and tools are dependencies of the project: the build
  downloads them. Never require people to install them on their system by hand.
- Lock each one to an exact version, and check the download against a hash. See
  `cmake/QuizDownloads.cmake` (Qt, Emscripten, Node.js) and
  `cmake/QuizDependencies.cmake` (Boost, SQLite, Catch2).
- Dependencies that only the tests use are downloaded only when the tests are
  built.
