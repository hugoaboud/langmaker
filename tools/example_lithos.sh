set -e

# clear 2>/dev/null || true
# cd build
# cmake ..
# make
# cd ..

# valgrind -s --leak-check=full ./build/langmaker header ~/git/lithos/lang/lithos.peg ~/git/lithos/lang/lithos.gsf -e

~/git/langmaker/build/langmaker parse ~/git/lithos/lang/lithos.peg ~/git/lithos/lang/lithos.gsf "$(cat PATH_TO_FILE)"

# rm -rf ~/git/lithos/lang/vscode
# valgrind -s --leak-check=full ./build/langmaker vscode ~/git/lithos/lang/.langmaker

# cd ~/git/lithos/lang/vscode
# npm i
# npm run compile            # the extension, into ./out
# npm run wasm               # the modules, into ./dist

# rm -rf src
# rm -rf node_modules

# cd ..
# mv vscode extension
# zip -r lithos.vsix extension
# mv extension vscode
# codium --install-extension lithos.vsix