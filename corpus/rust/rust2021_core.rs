pub struct Counter {
    pub value: u32,
}

pub trait Stepper {
    fn step(&mut self);
}

impl Stepper for Counter {
    fn step(&mut self) {
        self.value += 1;
    }
}

pub async fn run_counter() -> u32 {
    let mut c = Counter { value: 0 };
    c.step();
    println!("value={}", c.value);
    c.value
}
