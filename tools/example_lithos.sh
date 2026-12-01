set -e

# clear 2>/dev/null || true
# cd build
# cmake ..
# make
# cd ..

rm -rf ~/git/lithos/lang

valgrind -s --leak-check=full ./build/langmaker ~/git/lithos

cd ~/git/lithos/lang
sh build.sh 5

codium --extensionDevelopmentPath=/home/aboud/git/lithos/lang /home/aboud/git/lithos
