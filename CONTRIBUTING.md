# Contributing to Daemian

Thank you for your interest in Daemian. It is a personal project, built by one person for one machine, but issues and ideas are welcome.

## Before you start

- **Found a bug or have an idea?** Open an issue.
- **Want to send code or documentation?** Open an issue first and describe the change, so we can agree on it before you spend time on a pull request. Pull requests without a related issue may be closed.

Daemian is in early development. The [design document](docs/design.md) describes what it will do, and its [roadmap](docs/design.md#13-roadmap) lists the phases it is built in.

## Workflow

Daemian follows [GitHub Flow](https://docs.github.com/en/get-started/using-github/github-flow):

1. `main` always works, and nothing is committed to it directly.
2. Every change starts on a short-lived branch created from `main`.
3. The branch is pushed and opened as a pull request.
4. The pull request is reviewed, then merged with **Squash and merge**, so each pull request becomes one commit on `main`.
5. The branch is deleted after the merge.

## Branch names

Name branches `type/description`:

- **`type`** is one of the commit types listed under [Commit messages](#commit-messages), chosen for the main change the branch makes.
- **`description`** is a short summary in lowercase kebab-case: words separated by hyphens, ideally starting with a verb.

Examples: `docs/add-readme`, `chore/add-gitattributes`, `fix/handle-empty-config`.

## Commit messages

Commits follow [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/):

```text
type(scope): subject

Body explaining what changed and why, wrapped at 72 characters.
```

| Type | Use it for |
|---|---|
| `feat` | A new feature |
| `fix` | A bug fix |
| `docs` | Documentation only |
| `test` | Adding or changing tests |
| `refactor` | A code change that neither fixes a bug nor adds a feature |
| `perf` | A change that improves performance |
| `style` | Formatting only, with no change in behavior |
| `build` | The build system or dependencies |
| `ci` | Continuous integration configuration |
| `chore` | Repository maintenance that changes neither code nor documentation |

- **Scope** is optional and names the part of Daemian that changed, for example `feat(policy): …` or `fix(audit): …`.
- **Subject:** imperative mood ("add", not "added"), lowercase after the colon, no final period, about 50 characters. It should complete the sentence *"If applied, this commit will …"*.
- **Body:** optional for small changes. Separate it from the subject with a blank line, wrap it at 72 characters, and explain *what* changed and *why* rather than how.

## Pull requests

- Keep each pull request to one concern.
- Write the title as a Conventional Commits subject. With squash-and-merge it becomes the commit subject on `main`, and GitHub appends the pull request number, for example `docs: add README (#2)`.
- Start the description with a **Summary**. Add **Notes** for anything a reviewer should know.
- Link the issue the pull request resolves, for example `Closes #12`.
- Review your own diff in **Files changed** before asking for review.

## Building and testing

The [README](README.md#building) lists the tools you need and the commands to configure, build and test. Before you open a pull request, make sure this passes:

```console
$ cmake --build --preset debug
$ ctest --preset debug
```

CI runs the same build and tests on every pull request.

- **Tests:** unit tests use GoogleTest and live in `test/unit/`. A change in behavior comes with a test.
- **Where code goes:** the daemon's logic belongs in the `daemian_core` library, so tests can link it. `src/daemian/` holds only `main.cpp`.

## Code style

- **Formatting:** C++ is formatted with `clang-format`, using the Google style set in [`.clang-format`](.clang-format). Format the files you changed with `clang-format -i <files>`.
- **Static analysis:** [`.clang-tidy`](.clang-tidy) lists the checks in use. Editors that use clangd show them as you type, once the `debug` preset has been configured.

## Design changes

Changes to how Daemian works start in the [design document](docs/design.md). Significant decisions are also recorded as Architecture Decision Records in `docs/adr/`.

## Line endings

All text files use LF line endings. [`.gitattributes`](.gitattributes) enforces this on every platform, so no editor setting is needed.

## License

By contributing, you agree that your contributions are licensed under the [MIT License](LICENSE).
