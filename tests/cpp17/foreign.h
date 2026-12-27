#ifndef FOREIGN_H
#define FOREIGN_H

class foreign : public expression
{
  public:
	explicit foreign(const YYNODESTATE &state)
		: expression(state)
	{
	}

	Kind getKind() const override
	{
		return static_cast<Kind>(-1);
	}
};

#endif
