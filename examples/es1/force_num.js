// test unary + operator

var a = 42;
var s = "42";
var n = null;

display(+a == 42);
display(+s == 42);
display(+n == 0);
display(+true == 1);
display(+false == 0);
display(+undefined != NaN);
