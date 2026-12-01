unsafe extern "C" {
    fn vex_native_ping() -> u32;
}

pub gen fn ticks() -> u32 {
    yield 1;
}
