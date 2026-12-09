#lang racket

;; =================================================================
;;
;; File: session02.rkt
;; Author: Pedro Pérez
;; Description: Implements recursive functions for numerical
;;              calculations and list processing.
;;
;; This file demonstrates recursion in Racket through several
;; examples, including:
;;
;; 1. Numerical operations: summation, displaying messages,
;;    generating sequences, and counting digits.
;; 2. List processing: calculating list length, summing elements,
;;    counting even numbers, and finding the greatest element.
;; 3. List generation: creating lists of zeros, ascending and
;;    descending sequences, and Fibonacci numbers.
;; 4. List transformations: adding a constant to each element,
;;    concatenating lists, and reversing a list.
;;
;; The functions use recursive definitions, conditional expressions,
;; pattern decomposition, and list operations.
;;
;; =================================================================

;; -----------------------------------------------------------------
;; Numerical recursion
;; -----------------------------------------------------------------

;; sum : Integer -> Integer
;; Calculates the sum of all integers from 1 to n.
;;
;; The base case returns zero when n is zero.
;; The recursive case adds n to the sum of all preceding integers.
(define sum
  (lambda (n)
    (cond
      ((= n 0) 0)
      (else (+ n (sum (- n 1)))))))

;; display : Integer -> Void
;; Displays the symbol 'hola exactly n times.
;;
;; The recursive case first displays the result of the call
;; with n - 1 and then prints 'hola.
;; The base case prints the final occurrence.
(define display
  (lambda (n)
    (cond
      ((= n 1) (writeln 'hola))
      (else (begin
              (display (sub1 n))
              (writeln 'hola))))))

;; sequence : Integer -> Void
;; Displays the integers from n down to 1.
;;
;; The recursive case prints n and then processes n - 1.
;; The base case prints 1 and terminates the recursion.
(define sequence
  (lambda (n)
    (cond
      ((= n 1) (writeln n))
      (else (begin
              (writeln n)
              (sequence (sub1 n)))))))

;; count-digits : Nonnegative-Integer -> Integer
;; Counts the number of decimal digits in a non-negative integer n.
;;
;; The base case returns one when n is smaller than 10.
;; The recursive case removes the last digit using integer
;; division by 10 and adds one to the resulting count.
(define count-digits
  (lambda (n)
    (cond
      ((< n 10) 1)
      (else (+ 1 (count-digits (quotient n 10)))))))

;; -----------------------------------------------------------------
;; List processing
;; -----------------------------------------------------------------

;; lst : List of Integers
;; Defines a sample list used by the list-processing functions.
(define lst '(2 1 3 6 5 4))

;; length : List -> Integer
;; Calculates the number of elements in a list.
;;
;; The base case returns zero for an empty list.
;; The recursive case counts the elements in the tail and adds one
;; for the head.
(define length
  (lambda (lst)
    (cond
      ((null? lst) 0)
      (else (+ 1 (length (cdr lst)))))))

;; add-elements : List of Numbers -> Number
;; Calculates the sum of all elements in a list.
;;
;; The base case returns zero for an empty list.
;; The recursive case adds the first element to the sum
;; of the remaining elements.
(define add-elements
  (lambda (lst)
    (cond
      ((null? lst) 0)
      (else (+ (car lst) (add-elements (cdr lst)))))))

;; count-even : List of Integers -> Integer
;; Counts the number of even integers in a list.
;;
;; The base case returns zero for an empty list.
;; If the first element is even, the function adds one to
;; the count obtained from the remaining elements.
;; Otherwise, it continues processing the tail without
;; incrementing the count.
(define count-even
  (lambda (lst)
    (cond
      ((null? lst) 0)
      ((even? (car lst)) (+ 1 (count-even (cdr lst))))
      (else (count-even (cdr lst))))))

;; greater : List of Numbers -> Number
;; Returns the greatest element in a list.
;;
;; The base case returns zero for an empty list.
;; The recursive case compares the first element with the
;; greatest value obtained from the remaining elements.
(define greater
  (lambda (lst)
    (cond
      ((null? lst) 0)
      (else
       (let ((result (greater (cdr lst))) (b 5) (c 3))
         (if (> (car lst) result) (car lst) result))))))

;; -----------------------------------------------------------------
;; List generation
;; -----------------------------------------------------------------

;; zeros : Nonnegative-Integer -> List of Integers
;; Generates a list containing n zeros.
;;
;; The base case returns an empty list when n is zero.
;; The recursive case adds a zero to the list generated
;; for n - 1.
(define zeros
  (lambda (n)
    (cond
      ((= n 0) '())
      (else (cons 0 (zeros (sub1 n)))))))

;; descending : Nonnegative-Integer -> List of Integers
;; Generates a list containing the integers from n down to 1.
;;
;; The base case returns an empty list when n is zero.
;; The recursive case adds n to the beginning of the list
;; generated for n - 1.
(define descending
  (lambda (n)
    (cond
      ((= n 0) '())
      (else (cons n (descending (sub1 n)))))))

;; ascending : Nonnegative-Integer -> List of Integers
;; Generates a list containing the integers from 1 to n.
;;
;; The base case returns an empty list when n is zero.
;; The recursive case appends n to the list generated
;; for n - 1.
(define ascending
  (lambda (n)
    (cond
      ((= n 0) '())
      (else (append (ascending (sub1 n)) (list n))))))

;; fibonacci-list : Positive-Integer -> List of Integers
;; Generates a list containing the first n Fibonacci numbers.
;;
;; The sequence starts with 1 and 1.
;; The base cases handle n = 1 and n = 2.
;; The recursive case obtains the previous list, calculates
;; the next Fibonacci number by adding its first two elements,
;; and inserts the new value at the beginning.
(define fibonacci-list
  (lambda (n)
    (cond
      ((<= n 1) '(1))
      ((= n 2) '(1 1))
      (else
       (let ((previous-list (fibonacci-list (sub1 n))))
         (cons (+ (car previous-list) (cadr previous-list))
               previous-list)))))

;; -----------------------------------------------------------------
;; List transformations
;; -----------------------------------------------------------------

;; add-two : List of Numbers -> List of Numbers
;; Returns a new list in which two is added to every element
;; of the input list.
;;
;; The base case returns an empty list.
;; The recursive case adds two to the head and recursively
;; processes the tail.
(define add-two
  (lambda (lst)
    (cond
      ((null? lst) '())
      (else (cons (+ 2 (car lst))
                  (add-two (cdr lst)))))))

;; my-append : List List -> List
;; Concatenates lst1 and lst2, preserving the order of their elements.
;;
;; The base case returns lst2 when lst1 is empty.
;; The recursive case preserves the head of lst1 and recursively
;; concatenates its tail with lst2.
(define my-append
  (lambda (lst1 lst2)
    (cond
      ((null? lst1) lst2)
      (else (cons (car lst1) (my-append (cdr lst1) lst2)))))

;; my-reverse : List -> List
;; Returns a new list containing the elements of the input list
;; in reverse order.
;;
;; The base case returns an empty list.
;; The recursive case reverses the tail and appends the original
;; head to the end of the resulting list.
(define my-reverse
  (lambda (lst)
    (cond
      ((null? lst) '())
      (else (append (my-reverse (cdr lst)) (list (car lst)))))))

;; -----------------------------------------------------------------