let arr = [3, 1, 4, 1, 5, 9, 2, 6];
arr.sort((a, b) => a - b);
print('排序：' + arr.join(','));
let o = { a: 1, b: 2 };
print('对象取值：' + (o.a + o.b));
print('模板串：' + `共 ${arr.length} 个数`);

function fib(n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
print('递归 fib(20)：' + fib(20));

class P { constructor(x) { this.x = x; } dbl() { return this.x * 2; } }
print('类：' + new P(21).dbl());

try {
    null.x;
} catch (e) {
    print('捕获异常：' + e.name);
}
console.log('console.log 也通');
