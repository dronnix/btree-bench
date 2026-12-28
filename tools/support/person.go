package support

import (
	"cmp"
	"strconv"
)

// Person is a large plain struct (216 bytes, no pointers) that is stored by
// value. Items are ordered by the ID field only.
// The same layout is used by the Rust, C and C++ benchmarks.
type Person struct {
	ID        uint64
	Age       uint32
	Zip       uint32
	Balance   float64
	FirstName [32]byte
	LastName  [32]byte
	Email     [64]byte
	Address   [64]byte
}

// MakePerson returns a Person with the given ID and with all other fields
// filled with data derived from the ID.
func MakePerson(id int) Person {
	var buf [20]byte
	num := strconv.AppendInt(buf[:0], int64(id), 10)
	p := Person{
		ID:      uint64(id),
		Age:     uint32(id % 100),
		Zip:     uint32(10000 + id%90000),
		Balance: float64(id) * 1.5,
	}
	copy(p.FirstName[copy(p.FirstName[:], "First"):], num)
	copy(p.LastName[copy(p.LastName[:], "Last"):], num)
	n := copy(p.Email[:], "person")
	n += copy(p.Email[n:], num)
	copy(p.Email[n:], "@example.com")
	n = copy(p.Address[:], num)
	copy(p.Address[n:], " Main Street")
	return p
}

// PersonLess reports whether a is ordered before b.
func PersonLess(a, b Person) bool {
	return a.ID < b.ID
}

// PersonCompare is a three-way comparison of a and b.
func PersonCompare(a, b Person) int {
	return cmp.Compare(a.ID, b.ID)
}
