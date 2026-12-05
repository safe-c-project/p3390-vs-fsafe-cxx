// Port of compile-fail/unsafe/object_mutable: change a mutable member through a const object.
struct Object {
  mutable int member{};
  void mutate() const {
    ++member;
  }
};
int main() {
  const Object obj{1};
  obj.mutate();
  obj.member++;
}
