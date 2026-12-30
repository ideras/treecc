#include "invalid_uses.h"

class hand_written : public intnum
{
  public:
	explicit hand_written(const YYNODESTATE &state)
		: intnum(state, 1)
	{
	}
};

void use(YYNODESTATE &state, intnum &node)
{
	ptr<intnum> created = state.intnumCreate(node.num);
	created->num = 0;
	hand_written(state).as<intnum>()->num = 0;
#ifdef RELEASE_NODES
	state.releaseNodes();
#endif
#ifdef COPY_NODE
	intnum copy(node);
#endif
#ifdef MOVE_NODE
	intnum moved(std::move(node));
#endif
#ifdef ASSIGN_NODE
	*created = node;
#endif
#ifdef CONSTRUCT_NODE
	delete new intnum(state, 1);
#endif
#ifdef CREATE_ABSTRACT_NODE
	state.expressionCreate();
#endif
#ifdef NUMBER_AS_KIND
	created->isA(1);
#endif
#ifdef CAST_TO_HAND_WRITTEN_NODE
	created->as<hand_written>()->num = 0;
#endif
#ifdef CAST_TO_OTHER_ROOT
	created->as<statement>()->size = 0;
#endif
#ifdef CAST_TO_BASE_TYPE
	created->as<printable>()->prefix();
#endif
}
