# Contributing

Thanks for helping Meow Protocol.

## License

By contributing, you agree that your contribution is licensed under
GPL-3.0-only for original project code. Third-party files keep their upstream licenses.

## Development

- Windows 10/11, Visual Studio 2022 with Desktop C++ and CMake.
- Build: `.\build.ps1`; full package: `.\build-unified.ps1`.
- Tests: `ctest -C Release --output-on-failure` from `build/`.
- Do not commit `deps/`, `build/`, `release-*/`, API keys, passwords, or
  personal chat logs.

## Pull requests

- Keep UI text in Simplified Chinese unless the change is specifically about
  localization.
- Include a screenshot for visible UI changes.
- Do not add GPL-incompatible dependencies without discussion.
- For input-method changes, test both the desktop app and TSF path.

## Reporting

Use GitHub Issues for bugs and feature requests. For security issues, follow
`SECURITY.md` instead of opening a public issue.
