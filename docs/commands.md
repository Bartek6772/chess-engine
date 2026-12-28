# Useful commands

See files worth refactoring
```bash
find src include -type f \( -name *.cpp -o -name *.hpp \) -exec wc -l {} \; | sort -nr
```