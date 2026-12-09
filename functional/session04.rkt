#lang racket

;; =================================================================
;;
;; File: session04.rkt
;; Author: Pedro Pérez
;; Description: Implements recursive functions and higher-order
;;              operations for matrices, binary trees, and lists.
;;
;; This file demonstrates several programming concepts in Racket:
;;
;; 1. Matrix operations: row addition, matrix addition, summation,
;;    and transposition.
;; 2. Binary trees: tree navigation, leaf detection, height
;;    calculation, balance checking, preorder traversal, and
;;    binary search tree insertion.
;; 3. Higher-order functions: passing functions as arguments,
;;    selecting arithmetic operators, and applying functions.
;; 4. List operations: random list generation and quicksort.
;; 5. Tail recursion: comparing recursive and tail-recursive
;;    implementations of factorial, even-number counting,
;;    and random list generation.
;;
;; The examples illustrate recursive definitions, accumulators,
;; function composition, and the use of built-in list operations.
;;
;; =================================================================

;; -----------------------------------------------------------------
;; Matrix operations
;; -----------------------------------------------------------------

;; m1 : Matrix of Numbers
;; Defines a sample 3 x 3 matrix.
(define m1 '((1 2 3)
             (4 5 6)
             (7 8 9)))

;; add-row : List of Numbers List of Numbers -> List of Numbers
;; Adds two rows element by element.
;;
;; The base case returns an empty list when row1 is empty.
;; The recursive case adds the first elements of both rows
;; and continues processing their tails.
(define add-row
  (lambda (row1 row2)
    (cond
      ((null? row1) '())
      (else (cons (+ (car row1) (car row2))
                  (add-row (cdr row1) (cdr row2)))))))

;; add-matrix : Matrix of Numbers Matrix of Numbers -> Matrix of Numbers
;; Adds two matrices element by element.
;;
;; The base case returns an empty matrix when m1 is empty.
;; The recursive case adds the first rows using add-row and
;; continues processing the remaining rows.
(define add-matrix
  (lambda (m1 m2)
    (cond
      ((null? m1) '())
      (else (cons (add-row (car m1) (car m2))
                  (add-matrix (cdr m1) (cdr m2)))))))

;; -----------------------------------------------------------------
;; Binary trees
;; -----------------------------------------------------------------

;; my-tree : Binary Tree
;; Defines a sample binary tree.
;;
;; Each node is represented as a three-element list:
;; (value left-subtree right-subtree).
;; An empty list represents an empty subtree.
(define my-tree
  '(8 (5
       (2 () ())
       (7 () ()))
      (9 ()
         (15
          (11 () ())
          ()))))

;; parent : Binary Tree -> Value
;; Returns the value stored at the root of a non-empty tree.
(define parent
  (lambda (tree)
    (car tree)))

;; left : Binary Tree -> Binary Tree
;; Returns the left subtree of a non-empty tree.
(define left
  (lambda (tree)
    (cadr tree)))

;; right : Binary Tree -> Binary Tree
;; Returns the right subtree of a non-empty tree.
(define right
  (lambda (tree)
    (caddr tree)))

;; leaf? : Binary Tree -> Boolean
;; Determines whether a non-empty tree is a leaf.
;;
;; A leaf is a node whose left and right subtrees are both empty.
;; An empty tree is not considered a leaf.
(define leaf?
  (lambda (tree)
    (cond
      ((null? tree) #f)
      (else (and (null? (left tree)) (null? (right tree)))))))

;; height : Binary Tree -> Integer
;; Calculates the height of a binary tree.
;;
;; The height of an empty tree is -1.
;; The height of a leaf is zero.
;; For any other node, the height is one plus the maximum
;; height of its left and right subtrees.
(define height
  (lambda (tree)
    (cond
      ((null? tree) -1)
      ((leaf? tree) 0)
      (else
       (let ((height-left (height (left tree)))
             (height-right (height (right tree))))
         (if (> height-left height-right) (add1 height-left) (add1 height-right)))))))

;; balanced? : Binary Tree -> Boolean
;; Determines whether a binary tree is height-balanced.
;;
;; A tree is considered balanced when the difference between
;; the heights of its left and right subtrees is at most one,
;; and both subtrees are also balanced.
;;
;; An empty tree is considered balanced.
(define balanced?
  (lambda (tree)
    (cond
      ((null? tree) #t)
      (else
       (let ((height-left (height (left tree)))
             (height-right (height (right tree))))
         (and (<= (abs (- height-left height-right)) 1)
              (balanced? (left tree))
              (balanced? (right tree))))))))

;; preorder : Binary Tree -> Void
;; Performs a preorder traversal of a binary tree.
;;
;; The traversal visits the root, then the left subtree,
;; and finally the right subtree.
;; Each visited node is printed to the output.
(define preorder
  (lambda (tree)
    (cond
      ((not (null? tree))
       (begin
         (writeln (parent tree))
         (preorder (left tree))
         (preorder (right tree)))))))

;; make-leaf : Value -> Binary Tree
;; Creates a leaf node containing the given value.
;; Both subtrees are initialized as empty lists.
(define make-leaf
  (lambda (number)
    (list number '() '())))

;; insert : Number Binary Search Tree -> Binary Search Tree
;; Inserts key into a binary search tree and returns the
;; resulting tree.
;;
;; If the tree is empty, a new leaf is created.
;; If key is smaller than the current node, it is inserted
;; into the left subtree.
;; If key is greater than the current node, it is inserted
;; into the right subtree.
;; Duplicate keys are not inserted.
(define insert
  (lambda (key tree)
    (cond
      ((null? tree) (make-leaf key))
      ((< key (parent tree))
       (if (null? (left tree))
           (list (parent tree) (make-leaf key) (right tree))
           (list (parent tree) (insert key (left tree)) (right tree))))
      ((> key (parent tree))
       (if (null? (right tree))
           (list (parent tree) (left tree) (make-leaf key))
           (list (parent tree) (left tree) (insert key (right tree))))))))

;; -----------------------------------------------------------------
;; Higher-order functions and list utilities
;; -----------------------------------------------------------------

;; aplica : (Number Number -> Number) Number Number -> Number
;; Applies the function fn to arguments a and b.
;; Demonstrates passing a function as an argument.
(define aplica
  (lambda (fn a b)
    (fn a b)))

;; tipo : Integer -> (Number Number -> Number)
;; Returns an arithmetic operator according to the given code:
;;
;; 1 -> addition (+)
;; 2 -> subtraction (-)
;; 3 -> multiplication (*)
;; Other values -> division (/)
(define tipo
  (lambda (n)
    (cond
      ((= n 1) +)
      ((= n 2) -)
      ((= n 3) *)
      (else /))))

;; LF : List of Arithmetic Functions
;; Defines a list containing the four basic arithmetic operators.
(define LF (list + - * /))

;; sum-matrix : Matrix of Numbers -> Number
;; Calculates the sum of all elements in a matrix.
;;
;; Each row is summed using apply and +.
;; The resulting row sums are then added together.
(define sum-matrix 
  (lambda (m1)
    (apply + (map (lambda (row) (apply + row)) m1))))

;; transpose : Matrix -> Matrix
;; Returns the transpose of a matrix.
;;
;; Uses map with list as the combining function to group
;; elements from corresponding positions in each row.
(define transpose
  (lambda (m1)
    (apply map list m1)))

;; create-random-list : Nonnegative-Integer -> List of Integers
;; Generates a list containing amount random integers
;; in the range [0, 99].
(define create-random-list
  (lambda (amount)
    (cond
      ((eq? amount 0) '())
      (else (cons (random 100) (create-random-list (sub1 amount)))))))

;; aux : List of Integers
;; Creates a sample list containing 20 random integers.
(define aux (create-random-list 20))

;; quicksort : List of Numbers -> List of Numbers
;; Sorts a list of numbers in ascending order using quicksort.
;;
;; The first element is selected as the pivot.
;; The remaining elements are partitioned into two lists:
;; elements smaller than the pivot and elements greater than
;; or equal to the pivot.
;; Both partitions are sorted recursively and combined
;; with the pivot using append.
(define quicksort
  (lambda (lst)
    (cond
      ((null? lst) '())
      (else (append
             (quicksort (filter (lambda (n) (< n (car lst))) (cdr lst)))
             (list (car lst))
             (quicksort (filter (lambda (n) (>= n (car lst))) (cdr lst))))))))

;; -----------------------------------------------------------------
;; Recursive and tail-recursive implementations
;; -----------------------------------------------------------------

;; fact1 : Positive-Integer -> Positive-Integer
;; Calculates the factorial of n using direct recursion.
;;
;; The base case returns one when n is one.
;; The recursive case multiplies n by the factorial of n - 1.
(define fact1
  (lambda (n)
    (cond
      ((= n 1) 1)
      (else (* n (fact1 (sub1 n)))))))

;; fact2 : Positive-Integer -> Positive-Integer
;; Calculates the factorial of n using a tail-recursive helper.
;;
;; The computation is delegated to fact2-aux, which maintains
;; an accumulator containing the partial factorial.
(define fact2
  (lambda (n)
    (fact2-aux n 1)))

;; fact2-aux : Positive-Integer Positive-Integer -> Positive-Integer
;; Tail-recursive helper for factorial calculation.
;;
;; The accumulator stores the product of the values processed
;; so far. When n reaches one, the accumulator contains n!.
(define fact2-aux
  (lambda (n acc)
    (cond
      ((= n 1) acc)
      (else (fact2-aux (sub1 n) (* n acc))))))

;; ce1 : List of Integers -> Integer
;; Counts the even numbers in a list using direct recursion.
;;
;; The base case returns zero for an empty list.
;; The recursive case increments the count when the first
;; element is even.
(define ce1
  (lambda (lst)
    (cond
      ((null? lst) 0)
      ((even? (car lst)) (+ 1 (ce1 (cdr lst))))
      (else (ce1 (cdr lst))))))

;; ce2 : List of Integers -> Integer
;; Counts the even numbers in a list using tail recursion.
;;
;; Initializes the accumulator to zero and delegates the
;; computation to ce2-aux.
(define ce2
  (lambda (lst)
    (ce2-aux lst 0)))

;; ce2-aux : List of Integers Integer -> Integer
;; Tail-recursive helper for counting even numbers.
;;
;; The accumulator stores the number of even elements found.
;; When the list is empty, the accumulator contains the final count.
(define ce2-aux
  (lambda (lst acc)
    (cond
      ((null? lst) acc)
      ((even? (car lst)) (ce2-aux (cdr lst) (add1 acc)))
      (else (ce2-aux (cdr lst) acc)))))

;; crl1 : Nonnegative-Integer -> List of Integers
;; Generates a list of amount random integers in the range [0, 99]
;; using direct recursion.
(define crl1
  (lambda (amount)
    (cond
      ((eq? amount 0) '())
      (else (cons (random 100) (crl1 (sub1 amount)))))))

;; crl2 : Nonnegative-Integer -> List of Integers
;; Generates a list of amount random integers in the range [0, 99]
;; using a tail-recursive helper.
;;
;; Initializes an empty accumulator and delegates the generation
;; process to crl2-aux.
(define crl2
  (lambda (amount)
    (crl2-aux amount '())))

;; crl2-aux : Nonnegative-Integer List of Integers -> List of Integers
;; Tail-recursive helper for random list generation.
;;
;; Each generated number is added to the beginning of the
;; accumulator. When amount reaches zero, the accumulator
;; contains the generated list.
(define crl2-aux
  (lambda (amount acc)
    (cond
      ((eq? amount 0) acc)
      (else (crl2-aux (sub1 amount) (cons (random 100) acc))))))

;; -----------------------------------------------------------------