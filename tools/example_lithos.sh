set -e

# clear 2>/dev/null || true
# cd build
# cmake ..
# make
# cd ..

# rm -rf ~/git/lithos/vscode
# valgrind -s --leak-check=full ./build/langmaker vscode ~/git/lithos/.langmaker

valgrind -s --leak-check=full ./build/langmaker header ~/git/lithos/lithos.peg ~/git/lithos/lithos.gsf -e

# cd ~/git/lithos/lang
# sh build.sh 5

# codium --extensionDevelopmentPath=/home/aboud/git/lithos/lang /home/aboud/git/lithos
