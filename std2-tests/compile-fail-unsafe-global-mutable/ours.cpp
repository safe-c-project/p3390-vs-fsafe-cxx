// Port of compile-fail/unsafe/global_mutable: write a mutable global.
int global = 1;
int main() {
  ++global;
}
