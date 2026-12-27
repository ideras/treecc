#ifndef FOREIGN_H
#define FOREIGN_H

class foreign : public expression
{
  public:
	explicit foreign(const YYNODESTATE &state)
		: expression(state)
	{
	}

	int getKind() const override
	{
		return -1;
	}
};

#endif
