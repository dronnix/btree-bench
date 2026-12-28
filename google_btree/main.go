package main

import (
	"github.com/google/btree"
	"github.com/tidwall/btree-bench/tools/support"
)

func bench0[T support.KeyType]() {
	var b *btree.BTreeG[T]
	support.Bench(
		func() { b = btree.NewOrderedG[T](32) },
		func(key T) { support.AssertN2(b.ReplaceOrInsert(key)) },
		func(key T) { support.Assert2(b.Get(key)) },
	)
}

func benchPerson() {
	var b *btree.BTreeG[support.Person]
	support.Bench(
		func() { b = btree.NewG(32, support.PersonLess) },
		func(key support.Person) {
			_, replaced := b.ReplaceOrInsert(key)
			support.Assert(!replaced)
		},
		func(key support.Person) {
			_, ok := b.Get(key)
			support.Assert(ok)
		},
	)
}

func main() {
	bench0[int32]()
	bench0[uint64]()
	bench0[string]()
	benchPerson()
}
