set -e

rm -rf tools/vscode
./build/make-vscode-extension

cd tools/vscode
sh build.sh

codium --extensionDevelopmentPath=/home/aboud/git/langmaker/tools/vscode/ ~/git/langmaker