
- Use `struct` instead of `class` for every definition: private inheritance is not always preferred
- Use `float32` and do not mix them with `double`; UPD: __DON'T USE `float32`__, USE `float` everywhere!
- Don't use C++20 modules: unreadable linker exceptions
- Don't use unsigned variants of int
- Don't define 4 `ctors` for every obj
- Don't create `.cpp` file for every implementation, use _header only_ where possible and no compilation speed required
  Use `.cpp` separation & `pimpl` __ONLY__ when you are sure and have strong opinion about what you are doing
- For `#define` block use __WL\___ prefix
- __WL\_\___ for internal usage
