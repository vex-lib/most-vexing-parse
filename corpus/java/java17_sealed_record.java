package corpus.modern;

public sealed interface Shape permits Circle {}

public record Circle(double radius) implements Shape {}
