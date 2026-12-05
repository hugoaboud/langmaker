set -e

# valgrind -s --leak-check=full build/langmaker parse langs/lspec/lspec.peg "$(cat langs/lspec/x.lspec)"
# valgrind -s --leak-check=full build/langmaker parse langs/lspec/lspec.peg langs/lspec/lspec.gsf "$(cat langs/lspec/x.lspec)"

# valgrind -s --leak-check=full build/langmaker parse langs/cfgt/cfgt.peg "$(cat langs/.langmaker)"
# valgrind -s --leak-check=full build/langmaker parse langs/cfgt/cfgt.peg langs/cfgt/cfgt.gsf "$(cat langs/.langmaker)"

valgrind -s --leak-check=full build/langmaker wasm langs/cfgt/cfgt.peg langs/cfgt/cfgt.gsf --embed