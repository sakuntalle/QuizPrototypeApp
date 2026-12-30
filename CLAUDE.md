# QuizApp

## Documentation

- Keep `docs/architecture.md` up to date with the code: a change to the parts,
  the messages, the states or the flows that it describes also changes the text
  and the diagrams there, in the same commit.

## Third-party code

- Third-party libraries and tools are dependencies of the project: the build
  downloads them. Never require people to install them on their system by hand.
- Lock each one to an exact version, and check the download against a hash.
  All of them go through `quiz_fetch` in `cmake/QuizDownloads.cmake`, which
  keeps them in `build/deps`. Don't use other ways to download, such as
  FetchContent, npm or a tool's own installer.
- Lock the actions in `.github/workflows` to a commit.
- Dependencies that only the tests use are downloaded only when the tests are
  built.
