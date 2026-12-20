all: tokens parsed situated generated ir assembly object

tokens:
	../build/requitec --emit=tokens ../build/test.rq -o ../build/test.tokens.csv

parsed:
	../build/requitec --emit=parsed ../build/test.rq -o ../build/test.parsed.drq

situated:
	../build/requitec --emit=situated ../build/test.rq -o ../build/test.situated.drq

generated:
	../build/requitec --emit=generated ../build/test.rq -o ../build/test.generated.grq

ir:
	../build/requitec --emit=ir ../build/test.rq -o ../build/test.ir

assembly:
	../build/requitec --emit=assembly ../build/test.rq -o ../build/test.s

object:
	../build/requitec --emit=object ../build/test.rq -o ../build/test.o
