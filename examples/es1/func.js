function f1() {
    return 42;
}

function f2(n) {
    return n * 2;
}

function f3(n) {
    return f2(n);
}

function f4(a, b) {
    return a + b;
}

display(f1() == 42);
display(f2(21) == 42);
display(f3(21) == 42);
display(f4(1) != NaN);
