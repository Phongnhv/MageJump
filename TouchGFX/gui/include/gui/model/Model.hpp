#ifndef MODEL_HPP
#define MODEL_HPP

class ModelListener;

class Model
{
public:
    Model();

    void bind(ModelListener* listener)
    {
        modelListener = listener;
    }

    void tick();
    
    // Static highscore để chia sẻ giữa các screen
    static int highScore;
    
protected:
    ModelListener* modelListener;
};

#endif // MODEL_HPP
