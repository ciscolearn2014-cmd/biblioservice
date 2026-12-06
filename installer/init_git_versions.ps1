# Ініціалізація репозиторію з окремими гілками/тегами для кожної версії (v1.0.0, v2.0.0, v2.0.1)
$ErrorActionPreference = "Stop"

git init
git add .
git commit -m "chore: initial repository with separate versions v1.0.0, v2.0.0, v2.0.1, tests and installer"

git checkout -b release/v1.0.0
git tag -a v1.0.0 -m "Release v1.0.0: base books, readers, suppliers, MySQL"

git checkout main
git checkout -b release/v2.0.0
git tag -a v2.0.0 -m "Release v2.0.0: CD/Video/Audio, conferences, extra services, roles"

git checkout main
git checkout -b release/v2.0.1
git tag -a v2.0.1 -m "Release v2.0.1: audit log, Help/About, unit tests, Inno Setup"

git checkout main
Write-Host "Git branches and tags v1.0.0, v2.0.0, v2.0.1 created."
