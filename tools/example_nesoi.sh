set -e

# clear 2>/dev/null || true
# cd build
# cmake ..
# make
# cd ..

rm -rf tmp/nesoi
cd tmp

valgrind -s --leak-check=full ../build/langmaker nesoi ../examples/nesoi/syntax.ebnf ../examples/nesoi/semantics.gsf --lss=../examples/nesoi/style.lss

cd nesoi
sh build.sh 5

codium --extensionDevelopmentPath=/home/aboud/git/langmaker/tmp/nesoi/vscode/ ~/git/langmaker/examples/nesoi