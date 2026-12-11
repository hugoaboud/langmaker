set -e

rm -rf tools/vscode
rm -rf tools/extension
rm -rf tools/langmaker.vsix

./build/langmaker vscode langs/.langmaker -o tools/vscode --live

cd tools/vscode
npm i
npm run wasm
npm run compile

mkdir docs
cp ../../docs/*.png docs
cp ../../README.md NOTATION.md

# codium --extensionDevelopmentPath=/home/aboud/git/langmaker/tools/vscode/ ~/git/langmaker/langs

cd ..
mv vscode extension
zip -r langmaker.vsix extension
mv extension vscode
codium --install-extension langmaker.vsix