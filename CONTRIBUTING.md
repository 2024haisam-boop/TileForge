# Contributing

Everyone works from a fork. `main` in the upstream repository is the integration branch, and only the lead merges into it.

## Set up once

```sh
gh repo fork mors-templar/TileForge --clone
cd TileForge
git remote -v   # origin is your fork, upstream is mors-templar/TileForge
```

## For each pull request

```sh
git fetch upstream
git switch -c <branch> upstream/main
# work, commit, build, test
git push -u origin <branch>
gh pr create --repo mors-templar/TileForge --base main
```

- Commit from your own GitHub account, with an email address linked to it, so the work is credited to you.
- Make two or more focused commits per pull request.
- Say what changed, how to run it, and what the tests printed.
- Stay inside your module's folders (see the [team plan](docs/team-plan.md)). New `.cpp` files in `src/` and `tests/<module>/test_*.cpp` are picked up without editing CMake.
- The headers in `include/tileforge/` are the shared contract. To change one, open a small pull request with only that change and tell the team.

## Merging

The lead merges when a teammate has reviewed the pull request and both CI builds pass. Use **Create a merge commit**, not squash, so that each member's commits stay in the history.
