template<typename T+, typename... Ts+>
box<T> make_box(Ts... args) safe where(T:T(rel args...));