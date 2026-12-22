set -e

# Cleanup
rm -rf tools/vscode
rm -rf tools/extension
rm -rf tools/langmaker.vsix

# Generate vscode extension
./build/langmaker vscode langs/.langmaker -o tools/vscode --live

# Build vscode extension
cd tools/vscode
npm i
npm run wasm
npm run compile

# Cleanup extension dev dependencies
rm -rf src
rm -rf node_modules

# Bundle docs
mkdir docs
cp ../../docs/vid/*.png docs
cp ../../docs/NOTATIONS.md NOTATIONS.md

# Run VSCode with live extension
# codium --extensionDevelopmentPath=/home/aboud/git/langmaker/tools/vscode/ ~/git/langmaker/langs

# Pack extension as VSIX
cd ..
mv vscode extension
zip -r langmaker.vsix extension
mv extension vscode

# Install extension
codium --install-extension langmaker.vsix