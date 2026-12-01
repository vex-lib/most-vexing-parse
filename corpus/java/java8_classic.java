package corpus.jni;

public interface Greeter {
    String greet(String name);
}

public final class ClassicApp implements Greeter {
    public native int nativeHash(String input);

    @Override
    public String greet(String name) {
        return "Hello " + name;
    }

    public static void main(String[] args) {
        ClassicApp app = new ClassicApp();
        System.out.println(app.greet("Vex"));
    }
}
