CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -g
SANFLAGS ?= -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD := build

.PHONY: all test test2 test3 san san2 san3 demo app app-san clean

all: test

# Plain build of the unit tests - must show zero warnings.
$(BUILD)/test_member1: member1/tests/test_member1.cpp member1/member1_snippet.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD)/test_member1_san: member1/tests/test_member1.cpp member1/member1_snippet.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $< -o $@

$(BUILD)/member1_demo: member1/member1_demo.cpp member1/member1_snippet.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD)/member1_demo_san: member1/member1_demo.cpp member1/member1_snippet.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $< -o $@

# The merged single submission file (all eight sections done, no stubs left).
$(BUILD)/ContactManager: ContactManager_GX.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD)/ContactManager_san: ContactManager_GX.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $< -o $@

app: $(BUILD)/ContactManager
	./$(BUILD)/ContactManager

app-san: $(BUILD)/ContactManager_san
	printf '0\n' | ./$(BUILD)/ContactManager_san

# Member 2's unit tests (compiles the merged file, renames its main() away).
$(BUILD)/test_member2: member2/tests/test_member2.cpp ContactManager_GX.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -DGX_NO_APP_MAIN $< -o $@

$(BUILD)/test_member2_san: member2/tests/test_member2.cpp ContactManager_GX.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) -DGX_NO_APP_MAIN $< -o $@

test2: $(BUILD)/test_member2
	./$(BUILD)/test_member2

san2: $(BUILD)/test_member2_san
	./$(BUILD)/test_member2_san

# Member 3's unit tests (manager, file I/O, undo).
$(BUILD)/test_member3: member3/tests/test_member3.cpp ContactManager_GX.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -DGX_NO_APP_MAIN $< -o $@

$(BUILD)/test_member3_san: member3/tests/test_member3.cpp ContactManager_GX.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) -DGX_NO_APP_MAIN $< -o $@

test3: $(BUILD)/test_member3
	./$(BUILD)/test_member3

san3: $(BUILD)/test_member3_san
	./$(BUILD)/test_member3_san

# Unit tests, normal build.
test: $(BUILD)/test_member1
	./$(BUILD)/test_member1

# Unit tests + demo under AddressSanitizer / UndefinedBehaviorSanitizer.
# LeakSanitizer runs at exit: any leaked Contact_GX or history node fails here.
san: $(BUILD)/test_member1_san $(BUILD)/member1_demo_san
	./$(BUILD)/test_member1_san
	./$(BUILD)/member1_demo_san > /dev/null

demo: $(BUILD)/member1_demo
	./$(BUILD)/member1_demo

clean:
	rm -rf $(BUILD)
