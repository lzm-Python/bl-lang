package main

import "fmt"

func main() {
	s := 0
	for i := 1; i <= 9; i++ {
		s += i
	}
	fmt.Printf("Go 版：%d\n", s)
}
