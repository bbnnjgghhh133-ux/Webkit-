//@ requireOptions("--useIteratorJoin=1")

function assert(a, text) {
    if (!a)
        throw new Error(`Failed assertion: ${text}`);
}

function sameValue(a, b) {
    if (a !== b)
        throw new Error(`Expected ${b} but got ${a}`);
}

function shouldThrow(fn, error, message) {
    try {
        fn();
        throw new Error('Expected to throw, but succeeded');
    } catch (e) {
        if (!(e instanceof error))
            throw new Error(`Expected to throw ${error.name} but got ${e.name}`);
        if (e.message !== message)
            throw new Error(`Expected ${error.name} with '${message}' but got '${e.message}'`);
    }
}

sameValue([1, 2, 3].values().join(), "1,2,3");
sameValue([1, 2, 3].values().join(""), "123");
sameValue([1, 2, 3].values().join(","), "1,2,3");
sameValue([1, 2, 3].values().join(", "), "1, 2, 3");
sameValue([1, 2, 3].values().join({ toString() { return "|"; } }), "1|2|3");

{
    let nextGetCount = 0;
    class Iter extends Iterator {
        get next() {
            nextGetCount++;
            let i = 1;
            return function() {
                if (i > 5)
                    return { value: i, done: true }
                return { value: i++, done: false }
            }
        };
    };
    const iter = new Iter;
    sameValue(nextGetCount, 0);
    sameValue(iter.join(", "), "1, 2, 3, 4, 5");
    sameValue(nextGetCount, 1);
}

{
    function* gen() {
        yield 1;
        yield 2;
        yield 3;
        yield 4;
        yield 5;
    }
    sameValue(gen().join("|"), "1|2|3|4|5");
}

{
    const arr = [1, 2, 3, 4, 5];
    const iter = arr[Symbol.iterator]();
    assert(iter.join === Iterator.prototype.join);
    sameValue(iter.join(""), "12345");
}

{
    const invalidIterators = [
        1,
        1n,
        true,
        false,
        null,
        undefined,
        Symbol("symbol"),
    ];
    for (const invalidIterator of invalidIterators) {
        shouldThrow(function () {
            Iterator.prototype.join.call(invalidIterator);
        }, TypeError, "Iterator.prototype.join requires that |this| be an Object.");
    }
}
