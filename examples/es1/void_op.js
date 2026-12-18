// test void operator

var n1 = void 0;

display(n1 == undefined);

var n2 = void(void(1 + 1));

display(n2 == undefined);
