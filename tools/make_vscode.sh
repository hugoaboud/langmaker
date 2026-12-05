set -e

rm -rf tools/vscode
rm -rf tools/extension
rm -rf tools/langmaker.vsix

./build/langmaker vscode langs/.langmaker -o tools/vscode

cd tools/vscode
npm i
npm run wasm
npm run compile

codium --extensionDevelopmentPath=/home/aboud/git/langmaker/tools/vscode/ ~/git/langmaker/langs

# sh build.sh

# mkdir docs
# cp ../../docs/*.png docs

# cd ..

# # codium --extensionDevelopmentPath=/home/aboud/git/langmaker/tools/vscode/ ~/git/langmaker/schema

# mv vscode extension
# zip -r langmaker.vsix extension
# rm -rf extension
# codium --install-extension langmaker.vsix