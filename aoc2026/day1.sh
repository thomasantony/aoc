#!/bin/bash
cat day1.txt | sort | uniq -c | sort | head -n3 |  awk '{print $2}'

